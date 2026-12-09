#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/* 初始化：让 SysTick 每 1ms 中断一次，并启动毫秒计数 */
void Delay_Init(void);

/* 读取当前毫秒计数（开机后一直累加，溢出会自动回绕） */
uint32_t Delay_GetTick(void);

/* 阻塞延时：Delay_a(100) 就是延时 100ms（时间可任意自定义） */
void Delay_a(uint32_t ms);

/* 非阻塞超时判断：从 start 时刻算起，是否已经过去 ms 毫秒
   返回 1 = 已超时，返回 0 = 还没到 */
uint8_t Delay_Elapsed(uint32_t start, uint32_t ms);

#endif /* __DELAY_H */