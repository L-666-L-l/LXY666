/**
  ******************************************************************************
  * @file    bsp_beep.h
  * @brief   蜂鸣器驱动头文件
  * @note    野火指南者：PA8 -> R12(1K) -> Q1(S8550, PNP) -> 蜂鸣器
  *          ==> PA8 输出低电平时三极管导通，蜂鸣器响
  ******************************************************************************
  */
#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

void BEEP_Init(void);       /* 引脚初始化，默认不响 */
void BEEP_On(void);         /* 开始响               */
void BEEP_Off(void);        /* 停止响               */
void BEEP_Toggle(void);     /* 响 / 停 翻转         */

#endif /* __BSP_BEEP_H */
