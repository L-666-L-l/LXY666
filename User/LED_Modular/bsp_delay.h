/**
  ******************************************************************************
  * @file    bsp_delay.h
  * @brief   软件延时（不使用任何定时器 / SysTick 中断）
  * @note    延时靠空循环实现，精度取决于主频与编译优化等级，
  *          若实测偏差大，调整 bsp_delay.c 中的 DELAY_LOOPS_PER_MS 即可。
  ******************************************************************************
  */
#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

void Delay_ms(uint32_t ms);

#endif /* __BSP_DELAY_H */
