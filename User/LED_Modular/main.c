/**
  ******************************************************************************
  * @file    main.c
  * @brief   程序入口：只做初始化和任务调度，不含任何业务逻辑
  * @note    不使用定时器（无 TIM、无 SysTick 中断），节拍由软件延时提供
  ******************************************************************************
  */
#include "stm32f10x.h"
#include "app_led.h"
#include "bsp_delay.h"

int main(void)
{
    App_LedInit();                          /* 外设与状态初始化 */

    while (1)
    {
        App_LedTask();                      /* 按键扫描 + 花色循环 + 蜂鸣器 */
        Delay_ms(APP_TASK_PERIOD_MS);       /* 固定 10ms 时间片，软件节拍 */
    }
}
