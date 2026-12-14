/**
  ******************************************************************************
  * @file    bsp_key.h
  * @brief   按键驱动头文件（外部中断 EXTI 版）
  * @note    野火指南者：K1 = PA0(EXTI0)、K2 = PC13(EXTI13)
  *          外部 4.7K 下拉到 GND，按下接 3V3 ==> 按下为高电平 ==> 上升沿触发
  *          与旧版区别：不再靠 10ms 轮询，"按下"这个沿直接进中断记录，
  *          主循环取事件即可，响应延迟从"最多一个扫描周期"降到微秒级。
  ******************************************************************************
  */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* Key_GetEvent() 返回值，按位表示"发生过一次按下"的按键 */
#define KEY1_EVENT      0x01
#define KEY2_EVENT      0x02

/* 消抖窗口（ms）：一次按下后，这么多毫秒内的抖动沿一律丢弃 */
#define KEY_DEBOUNCE_MS 20

void    Key_Init(void);         /* 引脚 + EXTI + NVIC 初始化 */
uint8_t Key_GetEvent(void);     /* 取出并清除按键事件，无事件返回 0 */

#endif /* __BSP_KEY_H */