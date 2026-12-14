/**
  ******************************************************************************
  * @file    app_led.c
  * @brief   LED 花色显示应用层（中断 + 串口版）
  *          花色顺序：红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝 -> 红绿蓝（循环）
  *          K1(PA0 / EXTI0)         : 花色显示 / 全部熄灭
  *          K2(PC13 / EXTI13)       : 蜂鸣器 响 / 停
  *          USART1(PA9/PA10,115200) : 向电脑上报状态；接收电脑下发的命令
  *
  *          串口输出（发给电脑）：
  *            复位/上电      -> "reset"
  *            每换一种花色   -> "LED: RED" 之类
  *            按 K1 / K2     -> "K1: display OFF" / "K2: beep ON"
  *          串口输入（电脑发给板子）：
  *            '1' 同 K1     '2' 同 K2     '?' 打印当前状态     其他字符原样回显
  ******************************************************************************
  */
#include "app_led.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_tick.h"
#include "bsp_usart.h"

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

/* ------------------------------ 运行时状态 ------------------------------ */
static uint8_t  s_step       = 0;   /* 当前花色序号                       */
static uint8_t  s_led_enable = 1;   /* K1 控制：1=显示中  0=全部熄灭      */
static uint8_t  s_beep_enable = 0;  /* K2 控制：1=蜂鸣器响 0=停           */
static uint32_t s_step_tick  = 0;   /* 上一次换花色的时刻（ms）           */

/**
  * @brief  输出指定序号的花色
  */
static void App_ShowPattern(uint8_t index)
{
    if (index >= PATTERN_NUM)
    {
        index = 0;
    }

    LED_SetMask(s_pattern[index]);
}

/**
  * @brief  往串口打一行 "KEY: xxx"
  */
static void App_SendTag(const char *tag, const char *text)
{
    Uart_SendString(tag);
    Uart_SendString(text);
    Uart_SendString("\r\n");
}

/**
  * @brief  上报当前状态（上电、'?' 命令都用它）
  */
static void App_ReportStatus(void)
{
    Uart_SendString("STATE: display=");
    Uart_SendString(s_led_enable ? "ON" : "OFF");
    Uart_SendString(" beep=");
    Uart_SendString(s_beep_enable ? "ON" : "OFF");
    Uart_SendString(" pattern=");
    Uart_SendString(s_pattern_name[s_step]);
    Uart_SendString(" (");
    Uart_SendUint((uint32_t)s_step + 1u);
    Uart_SendString("/");
    Uart_SendUint((uint32_t)PATTERN_NUM);
    Uart_SendString(")\r\n");
}

/**
  * @brief  花色显示 / 全部熄灭 翻转（K1 和串口 '1' 共用）
  * @param  src : 触发来源，串口上报用，例如 "K1" / "UART"
  */
static void App_ToggleDisplay(const char *src)
{
    s_led_enable = (uint8_t)(!s_led_enable);
    s_step_tick  = Tick_Get();                  /* 恢复时从当前花色重新计时 */

    App_SendTag(src, s_led_enable ? ": display ON" : ": display OFF");

    if (s_led_enable)
    {
        App_ShowPattern(s_step);                /* 亮的瞬间就补上，不用等下一个 500ms */
        App_SendTag("LED: ", s_pattern_name[s_step]);
    }
}

/**
  * @brief  蜂鸣器 响 / 停 翻转（K2 和串口 '2' 共用）
  */
static void App_ToggleBeep(const char *src)
{
    s_beep_enable = (uint8_t)(!s_beep_enable);
    App_SendTag(src, s_beep_enable ? ": beep ON" : ": beep OFF");
}

/**
  * @brief  处理串口收到的命令
  */
static void App_UartPoll(void)
{
    uint8_t ch;

    while (Uart_ReadByte(&ch))
    {
        switch (ch)
        {
            case '1':                           /* 和 K1 一样 */
                App_ToggleDisplay("UART");
                break;

            case '2':                           /* 和 K2 一样 */
                App_ToggleBeep("UART");
                break;

            case '?':                           /* 查状态 */
                App_ReportStatus();
                break;

            case '\r':
            case '\n':                          /* 换行符不处理，免得回显乱七八糟 */
                break;

            default:                            /* 其他字符原样回显，证明收到 */
                Uart_SendString("RX: ");
                Uart_SendByte(ch);
                Uart_SendString("\r\n");
                break;
        }
    }
}

/**
  * @brief  应用初始化：中断分组 + 外设初始化 + 恢复初始状态
  * @note   顺序不能乱：先立时基（按键消抖、串口上电延时都要用），再开中断
  */
void App_LedInit(void)
{
    /* 2 位抢占 + 2 位子优先级，后面 NVIC 里的数值都按这个分组解释 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    LED_Init();
    BEEP_Init();
    Tick_Init();                        /* SysTick 1ms 时基 */
    Key_Init();                         /* EXTI0 / EXTI15_10 中断 */
    Uart_Init();                        /* USART1 115200 + 接收中断 */

    s_step        = 0;
    s_led_enable  = 1;
    s_beep_enable = 0;
    s_step_tick   = Tick_Get();

    App_ShowPattern(s_step);            /* 上电先显示第一组：红 */

    /* 复位键按下 = 单片机重新启动，这里立刻吐一句 "reset"，
       上位机看到它就知道板子确实复位了。先等 100ms，等 CH340 稳一稳 */
    Tick_DelayMs(100);
    Uart_SendString("\r\nreset\r\n");
    App_ReportStatus();
}

/**
  * @brief  主循环任务：不再有固定调用周期，由 while(1) 全速调用
  */
void App_LedTask(void)
{
    uint8_t key_event = Key_GetEvent();

    /* ---------------- 1. 按键处理（事件来自中断） ---------------- */
    if (key_event & KEY1_EVENT)                     /* K1：显示 / 熄灭 */
    {
        App_ToggleDisplay("K1");
    }

    if (key_event & KEY2_EVENT)                     /* K2：蜂鸣器 响 / 停 */
    {
        App_ToggleBeep("K2");
    }

    /* ---------------- 2. 串口命令（收） ---------------- */
    App_UartPoll();

    /* ---------------- 3. 显示被关闭 ---------------- */
    if (!s_led_enable)
    {
        LED_AllOff();
        BEEP_Off();                                 /* 灯不显示时蜂鸣器一并停 */
        return;
    }

    /* ---------------- 4. 花色循环（SysTick 硬件计时） ---------------- */
    if ((uint32_t)(Tick_Get() - s_step_tick) >= APP_STEP_MS)
    {
        s_step_tick = Tick_Get();
        s_step = (uint8_t)((s_step + 1) % PATTERN_NUM);   /* 到末尾自动回到红 */
        App_ShowPattern(s_step);
        App_SendTag("LED: ", s_pattern_name[s_step]);     /* 换色也上报一次 */
    }

    /* ---------------- 5. 蜂鸣器输出 ---------------- */
    if (s_beep_enable)
    {
        BEEP_On();
    }
    else
    {
        BEEP_Off();
    }
}