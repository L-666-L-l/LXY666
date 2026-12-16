/**
  ******************************************************************************
  * @file    bsp_key.h
  * @brief   按键驱动头文件（外部中断 EXTI + FreeRTOS 队列）
  * @note    野火指南者：K1 = PA0(EXTI0)、K2 = PC13(EXTI13)
  *          外部 4.7K 下拉，按下为高电平 ==> 上升沿触发
  *
  *          和裸机版的区别：
  *          原来主循环 Key_GetEvent() 轮询一个全局变量；
  *          现在中断里直接把"哪个键被按下"塞进队列，任务阻塞等队列即可，
  *          不用轮询、不占 CPU，按键响应由中断唤醒任务完成。
  ******************************************************************************
  */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "queue.h"

/* 消抖窗口（ms）：一次按下后，这么多毫秒内的抖动沿一律丢弃 */
#define KEY_DEBOUNCE_MS     20

/* 队列深度：按键连按最多排队 8 次，再多丢弃 */
#define KEY_QUEUE_LEN       8

/* 按键编号：中断里放进队列、任务里判断用的"事件码"
   放在驱动头文件里，是因为中断服务函数和 Task_KEY 都要用它 */
#define KEY_ID_K1           1
#define KEY_ID_K2           2

void          Key_Init(void);           /* 建队列 + GPIO + EXTI + NVIC */
QueueHandle_t Key_GetQueue(void);       /* 取按键事件队列句柄 */

#endif /* __BSP_KEY_H */
