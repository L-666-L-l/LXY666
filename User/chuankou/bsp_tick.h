/**
  ******************************************************************************
  * @file    bsp_tick.h
  * @brief   1ms 系统时基（SysTick 中断提供）
  * @note    取代原来的 Delay_ms() 软件空循环：
  *          硬件定时，1ms 就是 1ms，不受主频/编译优化影响，
  *          主循环也不必再"卡"在延时里，随时可以响应按键。
  ******************************************************************************
  */
#ifndef __BSP_TICK_H
#define __BSP_TICK_H

#include "stm32f10x.h"

void     Tick_Init(void);               /* 启动 1ms 时基 */
uint32_t Tick_Get(void);                /* 读当前毫秒计数（溢出自然回绕） */
void     Tick_DelayMs(uint32_t ms);     /* 基于时基的阻塞延时（可选） */

#endif /* __BSP_TICK_H */