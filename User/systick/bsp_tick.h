/**
  ******************************************************************************
  * @file    bsp_tick.h
  * @brief   1ms 系统时基（SysTick 定时器）
  * @note    本文件顶替 LED_Modular 里的 bsp_delay.c/h：
  *          延时改由 SysTick 硬件计数器产生，1ms 就是 1ms，
  *          不再受主频、编译优化、空循环次数的影响。
  *
  *          默认走"查询方式"（SysTick 只跑计数器、不开中断），
  *          这样不必改动 User\stm32f10x_it.c 里已有的空 SysTick_Handler，
  *          原有工程文件一个都不用动，直接加文件就能编译。
  ******************************************************************************
  */
#ifndef __BSP_TICK_H
#define __BSP_TICK_H

#include "stm32f10x.h"

/* 0 = 查询方式：SysTick 不开中断，主循环调用 Tick_Service() 累加毫秒
   1 = 中断方式：每 1ms 进一次 SysTick_Handler
       切到 1 之前必须把 User\stm32f10x_it.c 里的空 SysTick_Handler 注释掉，
       否则链接报 SysTick_Handler multiply defined */
#define TICK_USE_INTERRUPT      0

void     Tick_Init(void);                            /* 启动 1ms 时基             */
void     Tick_Service(void);                         /* 刷新毫秒计数（查询方式用）*/
uint32_t Tick_Get(void);                             /* 读当前毫秒数              */
uint8_t  Tick_Elapsed(uint32_t *last, uint32_t ms);   /* 非阻塞定时，到期返回 1    */
void     Tick_DelayMs(uint32_t ms);                  /* 基于时基的阻塞延时（备用）*/

#endif /* __BSP_TICK_H */
