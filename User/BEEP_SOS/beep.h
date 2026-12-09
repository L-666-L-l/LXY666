#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 硬件（依据野火指南者原理图）：
 *   PA8 --R19(1K)-- Q4(S8550) 基极，基极另有 R12(10K) 下拉到地
 *   蜂鸣器 BEEP1 一端接 3V3，另一端接 Q4 集电极，D6(IN4148) 并在线圈上做续流
 *   ==> 高电平响（若你的板子实测极性相反，只改 beep.c 里的 BEEP_ACTIVE_LEVEL）
 */

/* ---------------- 模式一：响 / 停 交替 ---------------- */
#define BEEP_ON_MS_DEFAULT          200
#define BEEP_OFF_MS_DEFAULT         800

/* ---------------- 模式二：SOS（· · · - - - · · ·） ---------------- */
/* 摩尔斯基本单位：短音(·) = 1u，长音(-) = 3u，默认 1u = 200ms */
#define BEEP_SOS_UNIT_MS_DEFAULT    200

/* 初始化 PA8 为推挽输出，并先静音 */
void Beep_Init(void);

/* 立即响 / 立即停（直接操作 IO，不经过状态机） */
void Beep_On(void);
void Beep_Off(void);

/* 设置"响-停交替"模式的节奏，单位 ms */
void Beep_SetTime(uint32_t on_ms, uint32_t off_ms);

/* 启动"响-停交替"：先安静 off_ms，再响 on_ms，如此循环 */
void Beep_Start(void);

/* 启动 SOS：三短 三长 三短，无限循环；unit_ms 传 0 则用默认 200ms */
void Beep_SosStart(uint16_t unit_ms);

/* 停止鸣叫（任何模式下都立即静音） */
void Beep_Stop(void);

/* 状态机任务：必须放在 while(1) 里持续调用，非阻塞 */
void Beep_Task(void);

#endif /* __BEEP_H */
