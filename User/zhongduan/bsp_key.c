/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   按键驱动（外部中断 EXTI 版）
  *          K1(PA0)  -> EXTI0     上升沿中断
  *          K2(PC13) -> EXTI13    上升沿中断
  *
  *          设计要点：
  *          1) 中断里只做"记事件"，绝不点灯、不延时——中断越短越可靠；
  *          2) 消抖不用延时，而是看时间戳：20ms 内的重复沿直接丢弃；
  *          3) 顺手复核一次电平，把毛刺（沿来了但已经变低）挡掉。
  ******************************************************************************
  */
#include "bsp_key.h"
#include "bsp_tick.h"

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

/* K1 抢占优先级最高，K2 次之，SysTick 最低（见 bsp_tick.c） */
#define KEY1_PRE_PRIO   0
#define KEY2_PRE_PRIO   1

/* 读电平：按下 = 1 */
#define KEY1_IS_DOWN()  (((KEY1_PORT->IDR & KEY1_PIN) != 0) ? 1 : 0)
#define KEY2_IS_DOWN()  (((KEY2_PORT->IDR & KEY2_PIN) != 0) ? 1 : 0)

/* ------------------------------ 私有变量 -------------------------------- */
static volatile uint8_t  s_event = 0;                    /* 待处理事件 */
static volatile uint32_t s_last_tick[2] = { 0, 0 };      /* 各键上次被接受的时间 */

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
  * @brief  按键引脚初始化：下拉输入（按下为高电平）
  */
void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;      /* 下拉输入 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    Key_ExtiConfig(KEY1_PORT_SRC, KEY1_PIN_SRC, KEY1_LINE, KEY1_IRQn, KEY1_PRE_PRIO);
    Key_ExtiConfig(KEY2_PORT_SRC, KEY2_PIN_SRC, KEY2_LINE, KEY2_IRQn, KEY2_PRE_PRIO);

    /* 让上电后的第一次按下不会被消抖窗口误吞 */
    s_last_tick[0] = Tick_Get() - KEY_DEBOUNCE_MS;
    s_last_tick[1] = s_last_tick[0];
    s_event = 0;
}

/**
  * @brief  中断里的统一处理：清标志 + 消抖 + 记事件
  * @param  idx  : 0=K1  1=K2
  * @param  line : 对应的 EXTI 线
  */
static void Key_OnEdge(uint8_t idx, uint32_t line)
{
    uint32_t now;

    if (EXTI_GetITStatus(line) == RESET)
    {
        return;                             /* 不是本线触发，直接退出 */
    }
    EXTI_ClearITPendingBit(line);           /* 先清挂起，避免退出后又进一次 */

    now = Tick_Get();
    if ((uint32_t)(now - s_last_tick[idx]) < KEY_DEBOUNCE_MS)
    {
        return;                             /* 抖动沿，丢掉 */
    }

    if (idx == 0)
    {
        if (!KEY1_IS_DOWN())
        {
            return;                         /* 毛刺：沿来了但已经变低 */
        }
        s_event |= KEY1_EVENT;
    }
    else
    {
        if (!KEY2_IS_DOWN())
        {
            return;
        }
        s_event |= KEY2_EVENT;
    }

    s_last_tick[idx] = now;                 /* 这一次算数，开启消抖窗口 */
}

/**
  * @brief  取出并清除按键事件（读后清零，保证一次按下只处理一次）
  */
uint8_t Key_GetEvent(void)
{
    uint8_t  event;
    uint32_t primask = __get_PRIMASK();

    __disable_irq();                        /* 读-清零期间不让中断插进来 */
    event   = s_event;
    s_event = 0;
    __set_PRIMASK(primask);                 /* 恢复原来的开关中断状态 */

    return event;
}

/* ------------------------- 中断服务函数（名字固定） ---------------------- */
void EXTI0_IRQHandler(void)                 /* K1 = PA0 */
{
    Key_OnEdge(0, KEY1_LINE);
}

void EXTI15_10_IRQHandler(void)             /* K2 = PC13 在这条线上（10~15 共用） */
{
    Key_OnEdge(1, KEY2_LINE);
}