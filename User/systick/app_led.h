/**
  ******************************************************************************
  * @file    app_led.h
  * @brief   LED 花色显示应用层头文件（SysTick 时基版）
  * @note    与 LED_Modular 版接口一致，main() 只需按 APP_TASK_PERIOD_MS 周期
  *          调用 App_LedTask()，换色计时由 bsp_tick 的毫秒时基完成。
  ******************************************************************************
  */
#ifndef __APP_LED_H
#define __APP_LED_H

#include "stm32f10x.h"

/* 主循环调度周期（ms）：按键扫描按这个节奏走，10ms 天然完成消抖 */
#define APP_TASK_PERIOD_MS      10

/* 每种花色停留时间（ms）：改这一个数就能调节换色快慢 */
#define APP_STEP_MS             500

void App_LedInit(void);     /* 初始化时基与外设、显示第一组花色 */
void App_LedTask(void);     /* 周期任务：按键处理 + 花色循环     */

#endif /* __APP_LED_H */
