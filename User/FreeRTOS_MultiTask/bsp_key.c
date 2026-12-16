/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   按键驱动（外部中断 EXTI + FreeRTOS 队列版）
  *          K1(PA0)  -> EXTI0     上升沿中断
  *          K2(PC13) -> EXTI13    上升沿中断
  *
  *          设计要点（和裸机版一脉相承）：
  *          1) 中断里只做"记事件"，不点灯、不延时、不调普通 API；
  *          2) 消抖不用延时，看时间戳：20ms 内的重复沿直接丢弃；
  *          3) 事件通过 xQueueSendFromISR 送进队列，由 Task_KEY 消费；
  *          4) 中断优先级必须 ≥ configMAX_SYSCALL_INTERRUPT_PRIORITY(5)，
  *             否则不允许调用 FromISR 系列函数。
  ******************************************************************************
  */
#include "bsp_key.h"

/* ------------------------------ 硬件相关宏 ------------------------------ */
#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0
#define KEY1_LINE       EXTI_Line0
#define KEY1_IRQn       EXTI0_IRQn
#define KEY1_PORT_SRC   GPIO_PortSourceGPIOA
#define KEY1_PIN_SRC    GPIO_PinSource0

#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13
#define KEY2_LINE       EXTI_Line13
#define KEY2_IRQn       EXTI15_10_IRQn
#define KEY2_PORT_SRC   GPIO_PortSourceGPIOC
#define KEY2_PIN_SRC    GPIO_PinSource13

/* 中断优先级：必须 ≥5（数值），这里取 6，比内核的 15 高、比"不许调API的 0~4"低 */
#define KEY_PRE_PRIO    6

/* 读电平：按下 = 1 */
#define KEY1_IS_DOWN()  (((KEY1_PORT->IDR & KEY1_PIN) != 0) ? 1 : 0)
#define KEY2_IS_DOWN()  (((KEY2_PORT->IDR & KEY2_PIN) != 0) ? 1 : 0)

/* ------------------------------ 私有变量 -------------------------------- */
static QueueHandle_t s_key_queue = NULL;                 /* 按键事件队列 */
static volatile TickType_t s_last_tick[2] = { 0, 0 };    /* 各键上次被接受的时间 */

/**
  * @brief  配置一路 EXTI 线并打开对应中断
  */
static void Key_ExtiConfig(uint8_t port_src, uint8_t pin_src,
                           uint32_t line, uint8_t irq_ch, uint8_t pre_prio)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 把 EXTI 线映射到具体端口（PC13 必须做这步，PA0 是默认值） */
    GPIO_EXTILineConfig(port_src, pin_src);

    EXTI_InitStructure.EXTI_Line    = line;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;      /* 中断，不是事件 */
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;      /* 按下由低变高 */
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = irq_ch;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = pre_prio;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  按键初始化：先建队列，再开中断
  * @note   顺序不能反——中断里要用队列，队列没建好就按键会踩空指针
  */
void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    if (s_key_queue == NULL)
    {
        s_key_queue = xQueueCreate(KEY_QUEUE_LEN, sizeof(uint8_t));
    }

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;      /* 下拉输入 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    Key_ExtiConfig(KEY1_PORT_SRC, KEY1_PIN_SRC, KEY1_LINE, KEY1_IRQn, KEY_PRE_PRIO);
    Key_ExtiConfig(KEY2_PORT_SRC, KEY2_PIN_SRC, KEY2_LINE, KEY2_IRQn, KEY_PRE_PRIO);

    /* 让上电后的第一次按下不会被消抖窗口误吞 */
    s_last_tick[0] = 0;
    s_last_tick[1] = 0;
}

/**
  * @brief  取按键事件队列句柄
  */
QueueHandle_t Key_GetQueue(void)
{
    return s_key_queue;
}

/**
  * @brief  中断里的统一处理：清标志 + 消抖 + 发队列
  * @param  key_id : KEY_ID_K1 / KEY_ID_K2
  * @param  line   : 对应的 EXTI 线
  */
static void Key_OnEdge(uint8_t key_id, uint32_t line)
{
    BaseType_t woken = pdFALSE;
    TickType_t now;

    if (EXTI_GetITStatus(line) == RESET)
    {
        return;                             /* 不是本线触发，直接退出 */
    }
    EXTI_ClearITPendingBit(line);           /* 先清挂起，避免退出后又进一次 */

    now = xTaskGetTickCountFromISR();       /* 中断里取节拍要用带 FromISR 的版本 */
    if ((TickType_t)(now - s_last_tick[key_id - 1]) < pdMS_TO_TICKS(KEY_DEBOUNCE_MS))
    {
        return;                             /* 抖动沿，丢掉 */
    }

    /* 复核电平：沿来了但已经变低，说明是毛刺 */
    if ((key_id == KEY_ID_K1) && (!KEY1_IS_DOWN()))
    {
        return;
    }
    if ((key_id == KEY_ID_K2) && (!KEY2_IS_DOWN()))
    {
        return;
    }

    s_last_tick[key_id - 1] = now;          /* 这一次算数，开启消抖窗口 */

    xQueueSendFromISR(s_key_queue, &key_id, &woken);
    portYIELD_FROM_ISR(woken);              /* 若唤醒了更高优先级任务，退出中断时立刻切 */
}

/* ------------------------- 中断服务函数（名字固定） ---------------------- */
void EXTI0_IRQHandler(void)                 /* K1 = PA0 */
{
    Key_OnEdge(KEY_ID_K1, KEY1_LINE);
}

void EXTI15_10_IRQHandler(void)             /* K2 = PC13 在这条线上（10~15 共用） */
{
    Key_OnEdge(KEY_ID_K2, KEY2_LINE);
}
