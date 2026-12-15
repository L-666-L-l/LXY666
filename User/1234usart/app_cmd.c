/**
  ******************************************************************************
  * @file    app_cmd.c
  * @brief   串口命令控制应用层（Task06 USART1 command control）
  *
  *          PC（野火多功能调试助手）发一个字符，板子执行并回一行结果：
  *            '1' -> 红灯(PB5) 亮     回 "RED ON"
  *            '2' -> 红灯(PB5) 灭     回 "RED OFF"
  *            '3' -> 蜂鸣器(PA8) 响   回 "BEEP ON"
  *            '4' -> 蜂鸣器(PA8) 停   回 "BEEP OFF"
  *            '?' -> 查当前状态       回 "STATE: ..."
  *            其他字符                回 "unknown cmd: x"
  *            CR / LF                 直接忽略（串口助手每行结尾带的）
  *
  *          主循环全速轮询环形缓冲，不阻塞、不丢命令。
  ******************************************************************************
  */
#include "app_cmd.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_usart.h"

/* ------------------------------ 运行时状态 ------------------------------ */
static uint8_t s_red_on  = 0;   /* 0 = 红灯灭，1 = 红灯亮 */
static uint8_t s_beep_on = 0;   /* 0 = 不响，  1 = 响       */

/**
  * @brief  上电后等 CH340/USB 枚举稳定，约 100ms（空循环，不占定时器）
  * @note   V0.2.0 版调试助手打开串口比单片机慢，不等的话头两行会丢
  */
static void App_StartupDelay(void)
{
    volatile uint32_t i;

    for (i = 0; i < 800000u; i++)
    {
        __NOP();
    }
}

/**
  * @brief  打印命令菜单（对应调试助手看到的那段提示）
  */
static void App_PrintBanner(void)
{
    Uart_SendString("\r\n=== Task06 USART1 command control ===\r\n");
    Uart_SendString("Baud 115200 8-N-1.  Commands:\r\n");
    Uart_SendString(" 1 -> RED ON    2 -> RED OFF\r\n");
    Uart_SendString(" 3 -> BEEP ON   4 -> BEEP OFF\r\n");
    Uart_SendString("\r\n");
}

/**
  * @brief  上报当前执行状态
  */
static void App_PrintStatus(void)
{
    Uart_SendString("STATE: RED=");
    Uart_SendString(s_red_on ? "ON" : "OFF");
    Uart_SendString(" BEEP=");
    Uart_SendString(s_beep_on ? "ON" : "OFF");
    Uart_SendString("\r\n");
}

/**
  * @brief  应用初始化：外设初始化 + 默认输出 + 打印菜单
  */
void App_CmdInit(void)
{
    LED_Init();                         /* PB5 红 / PB0 绿 / PB1 蓝 */
    BEEP_Init();                        /* PA8 */
    Uart_Init();                        /* PA9=TX、PA10=RX，115200 8-N-1，收中断 */

    s_red_on  = 0;
    s_beep_on = 0;

    LED_AllOff();                       /* 上电三色全灭 */
    BEEP_Off();                         /* 上电不响   */

    App_StartupDelay();
    App_PrintBanner();
}

/**
  * @brief  主循环任务：取出所有已收到的字节并逐条执行
  */
void App_CmdTask(void)
{
    uint8_t ch;

    while (Uart_ReadByte(&ch))
    {
        switch (ch)
        {
            case '1':                                   /* 红灯亮 */
                LED_On(LED_RED);
                s_red_on = 1;
                Uart_SendString("RED ON\r\n");
                break;

            case '2':                                   /* 红灯灭 */
                LED_Off(LED_RED);
                s_red_on = 0;
                Uart_SendString("RED OFF\r\n");
                break;

            case '3':                                   /* 蜂鸣器响 */
                BEEP_On();
                s_beep_on = 1;
                Uart_SendString("BEEP ON\r\n");
                break;

            case '4':                                   /* 蜂鸣器停 */
                BEEP_Off();
                s_beep_on = 0;
                Uart_SendString("BEEP OFF\r\n");
                break;

            case '?':                                   /* 查状态 */
                App_PrintStatus();
                break;

            case '\r':
            case '\n':                                  /* 串口助手每行结尾带 CR/LF，忽略 */
                break;

            default:                                    /* 其他字符原样回显，方便确认收到了 */
                Uart_SendString("unknown cmd: ");
                Uart_SendByte(ch);
                Uart_SendString("\r\n");
                break;
        }
    }
}
