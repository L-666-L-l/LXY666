/**
  ******************************************************************************
  * @file    bsp_key.h
  * @brief   按键驱动头文件
  * @note    野火指南者：K1 = PA0(KEY1)、K2 = PC13(KEY2)
  *          外部 4.7K 下拉到 GND，按下接 3V3 ==> 按下读到高电平
  ******************************************************************************
  */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* Key_Scan() 返回值，按位表示"本次扫描刚刚按下"的按键 */
#define KEY1_EVENT      0x01
#define KEY2_EVENT      0x02

void    Key_Init(void);     /* 引脚初始化（下拉输入）                    */
uint8_t Key_Scan(void);     /* 非阻塞扫描，返回按下事件，无键返回 0      */

#endif /* __BSP_KEY_H */
