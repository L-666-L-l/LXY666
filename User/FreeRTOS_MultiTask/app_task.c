/**
  ******************************************************************************
  * @file    app_task.c
  * @brief   应用层：5 个 FreeRTOS 任务的实现 + 共享状态 + 日志通道
  *
  *          任务之间的协作关系（数据流）：
  *
  *            EXTI0/EXTI15_10 ──xQueueSendFromISR──► [按键队列] ──► Task_KEY ─┐
  *            USART1 RXNE     ──xQueueSendFromISR──► [命令队列] ──► Task_CMD ─┤
  *                                                                           ├─► 改 g_sys
  *            SysTick ──vTaskDelayUntil──► Task_LED  ◄── 读 g_sys ──────────┘
  *            SysTick ──vTaskDelay───────► Task_DHT11 ──► 写 g_sys
  *
  *            所有任务 ──App_Log()──► [日志队列] ──► Task_LOG ──► USART1 TX
  *
  *          一句话：中断只发消息，任务只处理消息，谁都不直接碰别人的硬件。
  ******************************************************************************
  */
#include "app_task.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* ------------------------------ 花色表 ---------------------------------- */
/* 每项是一个颜色掩码，想改顺序/组合只改这张表 */
static const uint8_t s_pattern[] =
{
    LED_RED,                            /* 红     */
    LED_GREEN,                          /*   绿   */
    LED_BLUE,                           /*     蓝 */
    LED_RED | LED_GREEN,                /* 红  绿 */
    LED_RED | LED_BLUE,                 /* 红  蓝 */
    LED_GREEN | LED_BLUE,               /*   绿蓝 */
    LED_RED | LED_GREEN | LED_BLUE      /* 红绿蓝 */
};

/* 花色名字，串口上报用，顺序必须和上面一一对应 */
static const char * const s_pattern_name[] =
{
    "RED", "GREEN", "BLUE", "RED+GREEN", "RED+BLUE", "GREEN+BLUE", "RED+GREEN+BLUE"
};

#define PATTERN_NUM     (sizeof(s_pattern) / sizeof(s_pattern[0]))

/* ------------------------------ 全局对象 -------------------------------- */
SysState_t    g_sys;                /* 共享状态，写操作一律进临界区 */
QueueHandle_t g_log_queue = NULL;   /* 日志队列 */

/* ============================ 基础服务 ============================ */

/**
  * @brief  格式化日志：把一行文字打包进队列，由 Task_LOG 统一输出
  * @note   为什么不让各任务直接 Uart_SendString？
  *         串口发送是"阻塞等 TXE"的，两个任务同时发就会互相插花，
  *         还可能让高优先级任务被低优先级任务拖住几十毫秒。
  *         统一走队列后，串口只归 Task_LOG 一个人用，天生互斥。
  */
void App_Log(const char *fmt, ...)
{
    LogMsg_t msg;
    va_list  ap;
    size_t   n;

    if (g_log_queue == NULL)
    {
        return;
    }

    va_start(ap, fmt);
    vsnprintf(msg.text, LOG_TEXT_MAX - 2, fmt, ap);   /* 留 2 字节给 "\r\n" */
    va_end(ap);

    n = strlen(msg.text);
    msg.text[n++] = '\r';
    msg.text[n++] = '\n';
    msg.text[n]   = '\0';

    /* 最多等 20ms，队列真的满了就丢掉这行，绝不阻塞业务任务 */
    (void)xQueueSend(g_log_queue, &msg, pdMS_TO_TICKS(20));
}

/**
  * @brief  显示 开/关 翻转（K1 与串口 '1' 共用）
  * @retval 翻转后的状态：1 = 开，0 = 关
  */
uint8_t App_ToggleDisplay(void)
{
    uint8_t now;

    /* 读-改-写三步，中间可能被别的任务打断，所以进临界区 */
    taskENTER_CRITICAL();
    g_sys.display_on = (uint8_t)(!g_sys.display_on);
    now = g_sys.display_on;
    taskEXIT_CRITICAL();

    return now;
}

/**
  * @brief  蜂鸣器 响/停 翻转（K2 与串口 '2' 共用）
  * @retval 翻转后的状态：1 = 响，0 = 停
  */
uint8_t App_ToggleBeep(void)
{
    uint8_t now;

    taskENTER_CRITICAL();
    g_sys.beep_on = (uint8_t)(!g_sys.beep_on);
    now = g_sys.beep_on;
    taskEXIT_CRITICAL();

    /* 立刻输出，不用等 Task_LED 下一个 500ms 周期 */
    if (now)
    {
        BEEP_On();
    }
    else
    {
        BEEP_Off();
    }

    return now;
}

/**
  * @brief  取一份状态快照（临界区内拷贝，避免读到"半新半旧"的组合）
  */
static void App_GetSnapshot(SysState_t *out)
{
    taskENTER_CRITICAL();
    *out = g_sys;
    taskEXIT_CRITICAL();
}

/* ============================ 任务实现 ============================ */

/**
  * @brief  任务 1：温湿度采集（优先级 5，最高）
  * @note   每 2s 读一次；读期间用 vTaskSuspendAll() 挂起调度器，
  *         保证 40 个数据位的微秒级时序不被打断。
  */
static void Task_DHT11(void *argument)
{
    int8_t  temp;
    uint8_t humi;
    uint8_t res;

    (void)argument;

    vTaskDelay(pdMS_TO_TICKS(DHT11_PERIOD_MS));      /* 上电先让传感器稳定 2s */

    for (;;)
    {
        vTaskSuspendAll();                          /* 关调度器：这段时间不许任务切换 */
        res = DHT11_Read(&temp, &humi);             /* 忙等约 21ms，中断仍可响应 */
        (void)xTaskResumeAll();                     /* 开调度器，顺带补上挂起期间的节拍 */

        taskENTER_CRITICAL();
        g_sys.dht_state = res;
        if (res == 0)
        {
            g_sys.temp = temp;
            g_sys.humi = humi;
        }
        taskEXIT_CRITICAL();

        if (res == 0)
        {
            App_Log("DHT11: Temp %dC Humi %d%%", (int)temp, (int)humi);
        }
        else if (res == 1)
        {
            App_Log("DHT11: no response, check wiring");
        }
        else
        {
            App_Log("DHT11: checksum error, discarding");
        }

        vTaskDelay(pdMS_TO_TICKS(DHT11_PERIOD_MS));  /* 采样间隔 ≥2s（说明书要求） */
    }
}

/**
  * @brief  任务 2：按键处理（优先级 4）
  * @note   平时阻塞在队列上不占 CPU，按键中断一到立刻被唤醒，
  *         响应延迟 = 中断延迟 + 任务切换时间，微秒级。
  */
static void Task_KEY(void *argument)
{
    uint8_t key_id;

    (void)argument;

    for (;;)
    {
        /* portMAX_DELAY：没按键就一直睡，CPU 让给别的任务 */
        if (xQueueReceive(Key_GetQueue(), &key_id, portMAX_DELAY) == pdPASS)
        {
            if (key_id == KEY_ID_K1)
            {
                if (App_ToggleDisplay())
                {
                    App_Log("K1: display ON");
                }
                else
                {
                    App_Log("K1: display OFF");
                }
            }
            else if (key_id == KEY_ID_K2)
            {
                if (App_ToggleBeep())
                {
                    App_Log("K2: beep ON");
                }
                else
                {
                    App_Log("K2: beep OFF");
                }
            }
        }
    }
}

/**
  * @brief  任务 3：串口命令解析（优先级 3）
  * @note   收到一个字节处理一个字节，和按键共用同一套状态，
  *         所以按键和串口命令永远不会"打架"。
  */
static void Task_CMD(void *argument)
{
    uint8_t ch;
    SysState_t st;

    (void)argument;

    for (;;)
    {
        if (xQueueReceive(Uart_GetRxQueue(), &ch, portMAX_DELAY) != pdPASS)
        {
            continue;
        }

        switch (ch)
        {
            case '1':                               /* 同 K1：显示 开/关 */
                App_Log("UART: display %s", App_ToggleDisplay() ? "ON" : "OFF");
                break;

            case '2':                               /* 同 K2：蜂鸣器 响/停 */
                App_Log("UART: beep %s", App_ToggleBeep() ? "ON" : "OFF");
                break;

            case '?':                               /* 查当前状态 */
                App_GetSnapshot(&st);
                App_Log("STATE: LED=%s BEEP=%s PAT=%d/%d",
                        st.display_on ? "ON" : "OFF",
                        st.beep_on ? "ON" : "OFF",
                        (int)st.step + 1, (int)PATTERN_NUM);
                App_Log("DHT11: T=%dC H=%d%% %s",
                        (int)st.temp, (int)st.humi,
                        (st.dht_state == 0) ? "OK" :
                        (st.dht_state == 1) ? "NO-RESP" : "CRC-ERR");
                break;

            case 'h':
            case 'H':                               /* 命令提示 */
                App_Log("CMD: 1=display 2=beep ?=state");
                break;

            case '\r':
            case '\n':                              /* 串口助手每行结尾带的，忽略 */
                break;

            default:                                /* 其他字符原样回显，证明收到 */
                App_Log("unknown cmd: %c", (char)ch);
                break;
        }
    }
}

/**
  * @brief  任务 4：花色显示 / 蜂鸣器输出（优先级 2，500ms 周期）
  * @note   用 vTaskDelayUntil 而不是 vTaskDelay：按"绝对时刻"排期，
  *         即使某次被高优先级任务（比如 DHT11 占了 21ms）挤了一下，
  *         下一个周期仍然对齐，不会累积误差。
  */
static void Task_LED(void *argument)
{
    TickType_t last_wake = xTaskGetTickCount();
    uint8_t    shown     = 0xFF;        /* 0xFF = 当前没有显示任何花色 */
    uint8_t    beep_out  = 0xFF;        /* 记录蜂鸣器上次输出，避免重复写引脚 */

    (void)argument;

    for (;;)
    {
        if (g_sys.display_on)
        {
            /* 走到下一个花色（到末尾自动回到红） */
            g_sys.step = (uint8_t)((g_sys.step + 1) % PATTERN_NUM);
            LED_SetMask(s_pattern[g_sys.step]);
            shown = g_sys.step;
            App_Log("LED: %s", s_pattern_name[g_sys.step]);
        }
        else if (shown != 0xFF)
        {
            LED_AllOff();
            shown = 0xFF;
        }

        /* 蜂鸣器跟随状态，只在变化时写一次引脚 */
        if (g_sys.beep_on != beep_out)
        {
            beep_out = g_sys.beep_on;
            if (beep_out)
            {
                BEEP_On();
            }
            else
            {
                BEEP_Off();
            }
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(LED_STEP_MS));
    }
}

/**
  * @brief  任务 5：日志输出（优先级 1，独占 USART1 发送）
  * @note   上电先等 100ms 让 CH340/USB 枚举稳定，否则头几行会丢。
  *         这里用的是 vTaskDelay 而不是空循环——等待期间 CPU 归别人。
  */
static void Task_LOG(void *argument)
{
    LogMsg_t msg;

    (void)argument;

    vTaskDelay(pdMS_TO_TICKS(150));

    Uart_SendString("\r\n==== STM32F103 + FreeRTOS Multi Task ====\r\n");
    Uart_SendString("USART1 115200 8-N-1\r\n");
    Uart_SendString("K1=display  K2=beep  |  UART: 1 2 ? h\r\n");

    for (;;)
    {
        if (xQueueReceive(g_log_queue, &msg, portMAX_DELAY) == pdPASS)
        {
            Uart_SendString(msg.text);
        }
    }
}

/* ============================ 初始化与创建 ============================ */

/**
  * @brief  应用初始化：建日志队列 + 恢复默认状态
  * @note   必须在创建任务之前调用；队列是任务之间的"通道"，通道先通再上人。
  */
void App_Init(void)
{
    g_log_queue = xQueueCreate(LOG_QUEUE_LEN, sizeof(LogMsg_t));

    g_sys.display_on = 1;       /* 上电默认：显示开、蜂鸣器关、第 0 组花色 */
    g_sys.beep_on    = 0;
    g_sys.step       = 0;
    g_sys.temp       = 0;
    g_sys.humi       = 0;
    g_sys.dht_state  = 1;       /* 还没读到数据，先当作"无响应" */
}

/**
  * @brief  创建 5 个任务
  * @note   任务创建成功后只是"就绪"，真正开始跑要等 vTaskStartScheduler()。
  */
void App_CreateTasks(void)
{
    BaseType_t ok = pdPASS;

    ok &= xTaskCreate(Task_DHT11, "DHT11", STK_DHT11, NULL, PRIO_DHT11, NULL);
    ok &= xTaskCreate(Task_KEY,   "KEY",   STK_KEY,   NULL, PRIO_KEY,   NULL);
    ok &= xTaskCreate(Task_CMD,   "CMD",   STK_CMD,   NULL, PRIO_CMD,   NULL);
    ok &= xTaskCreate(Task_LED,   "LED",   STK_LED,   NULL, PRIO_LED,   NULL);
    ok &= xTaskCreate(Task_LOG,   "LOG",   STK_LOG,   NULL, PRIO_LOG,   NULL);

    /* 有一个没建起来（一般是堆不够），直接停在这里，免得后面莫名其妙跑飞 */
    configASSERT(ok == pdPASS);
}

/* ============================ 内核钩子 ============================ */

/**
  * @brief  configASSERT 失败时停在这里，调试器里看调用栈即可定位
  */
void vAssertCalled(const char *file, int line)
{
    (void)file;
    (void)line;

    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

/**
  * @brief  栈溢出钩子（configCHECK_FOR_STACK_OVERFLOW = 2 时才会被调用）
  * @param  task     溢出任务的句柄
  * @param  taskName 溢出任务的名字，调试时看它就知道是哪个任务栈给小了
  */
void vApplicationStackOverflowHook(TaskHandle_t task, char *taskName)
{
    (void)task;
    (void)taskName;

    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

/**
  * @brief  堆分配失败钩子（configTOTAL_HEAP_SIZE 不够时被调用）
  * @note   真遇到了就调大 FreeRTOSConfig.h 里的 configTOTAL_HEAP_SIZE
  */
void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}
