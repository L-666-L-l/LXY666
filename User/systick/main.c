/**
  ******************************************************************************
  * @file    main.c
  * @brief   程序入口：只做初始化和任务调度，不含任何业务逻辑
  * @note    SysTick 时基版：不再用 Delay_ms() 卡住 CPU，
  *          主循环全速跑，每 10ms 用 Tick_Elapsed() 判定一次任务周期。
  ******************************************************************************
  */
#include "stm32f10x.h"
#include "app_led.h"
#include "bsp_tick.h"

int main(void)
{
    uint32_t last_task;

    App_LedInit();                          /* 时基 + 外设 + 状态初始化 */
    last_task = Tick_Get();

    while (1)
    {
        Tick_Service();                     /* 查询方式下刷新毫秒计数 */

        if (Tick_Elapsed(&last_task, APP_TASK_PERIOD_MS))
        {
            App_LedTask();                  /* 按键扫描 + 花色循环 + 蜂鸣器 */
        }
    }
}
