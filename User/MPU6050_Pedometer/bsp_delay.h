/**
  ******************************************************************************
  * @file    bsp_delay.h
  * @brief   Time base for the LCD and touch drivers.
  *
  *          Delay_ms() is driven by the SysTick 1 ms interrupt, Delay_us() is
  *          driven by the Cortex-M3 DWT cycle counter, which gives a stable
  *          microsecond reference without touching any timer peripheral.
  ******************************************************************************
  */
#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/**
  * @brief  Start the SysTick millisecond tick and the DWT cycle counter.
  */
void Delay_Init(void);

/**
  * @brief  Busy-wait for the given number of microseconds.
  * @param  us : microseconds to wait (1 .. 1000 recommended)
  */
void Delay_us(uint32_t us);

/**
  * @brief  Blocking delay in milliseconds.
  * @param  ms : milliseconds to wait
  */
void Delay_ms(uint32_t ms);

/**
  * @brief  Free running millisecond counter, wraps at 2^32.
  */
uint32_t GetTick(void);

#endif /* __BSP_DELAY_H */
