#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 硬件（依据野火指南者原理图）：
 *   PA8 --R19(1K)-- Q4(S8550) 基极，基极另有 R12(10K) 下拉到地
 *   蜂鸣器 BEEP1 一端接 3V3，另一端接 Q4 集电极，D6(IN4148) 并在线圈上做续流
 *   ==> 低边开关：PA8 输出高电平 -> 三极管导通 -> 蜂鸣器响
 *       若你的板子实测极性相反，只改 beep.c 里的 BEEP_ACTIVE_LEVEL
 */

/* 默认的"响"与"停"时间，单位 ms，可随时用 Beep_SetTime() 修改 */
#define BEEP_ON_MS_DEFAULT      200
#define BEEP_OFF_MS_DEFAULT     800

/* 初始化 PA8 为推挽输出，并先静音 */
void Beep_Init(void);

/* 立即响 / 立即停（直接操作 IO，不经过状态机） */
void Beep_On(void);
void Beep_Off(void);

/* 设置交替节奏：on_ms 响多久，off_ms 停多久（单位 ms） */
void Beep_SetTime(uint32_t on_ms, uint32_t off_ms);

/* 启动 / 停止"响-停"交替 */
void Beep_Start(void);
void Beep_Stop(void);

/* 状态机任务函数：必须放在 while(1) 里一直调用，非阻塞 */
void Beep_Task(void);

#endif /* __BEEP_H */