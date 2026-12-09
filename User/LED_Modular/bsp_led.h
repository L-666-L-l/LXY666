/**
  ******************************************************************************
  * @file    bsp_led.h
  * @brief   RGB LED 驱动头文件
  * @note    野火指南者：PB5=红(470R)、PB0=绿(330R)、PB1=蓝(100R)
  *          LED 阳极公共接 3V3（共阳极）==> 引脚输出低电平点亮
  ******************************************************************************
  */
#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* 颜色掩码：可用 "|" 组合，例如 LED_RED | LED_BLUE 表示红蓝同亮 */
#define LED_RED         0x01
#define LED_GREEN       0x02
#define LED_BLUE        0x04
#define LED_COLOR_ALL   (LED_RED | LED_GREEN | LED_BLUE)

void LED_Init(void);                    /* 引脚初始化，默认全灭     */
void LED_On(uint8_t color);             /* 点亮指定颜色（可多位）   */
void LED_Off(uint8_t color);            /* 熄灭指定颜色（可多位）   */
void LED_Toggle(uint8_t color);         /* 翻转指定颜色（可多位）   */
void LED_AllOff(void);                  /* 三种颜色全部熄灭         */
void LED_SetMask(uint8_t mask);         /* 按掩码整体刷新三色状态   */

#endif /* __BSP_LED_H */
