/**
  ******************************************************************************
  * @file    app_led.h
  * @brief   LED 花色显示应用层头文件
  * @note    main() 里只需死循环调用 App_LedTask()，不再需要配平 10ms 时间片：
  *          换花色的节拍由 SysTick 提供，按键由 EXTI 中断提供。
  ******************************************************************************
  */
#ifndef __APP_LED_H
#define __APP_LED_H

#include "stm32f10x.h"

/* 换一种花色的间隔（ms） */
#define APP_STEP_MS     500

void App_LedInit(void);     /* 初始化本应用用到的所有外设（含中断） */
void App_LedTask(void);     /* 主循环任务：取按键事件 + 花色循环 + 蜂鸣器 */

#endif /* __APP_LED_H */