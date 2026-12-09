/**
  ******************************************************************************
  * @file    app_led.h
  * @brief   LED 花色显示应用层头文件
  * @note    main() 只需按固定周期调用 App_LedTask()，无需关心底层引脚与状态机
  ******************************************************************************
  */
#ifndef __APP_LED_H
#define __APP_LED_H

#include "stm32f10x.h"

/* 应用层任务调度周期（ms），main() 必须按此周期调用 App_LedTask() */
#define APP_TASK_PERIOD_MS      10

void App_LedInit(void);     /* 初始化本应用用到的所有外设        */
void App_LedTask(void);     /* 周期任务：按键处理 + 花色循环     */

#endif /* __APP_LED_H */
