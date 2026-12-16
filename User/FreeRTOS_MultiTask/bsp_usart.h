/**
  ******************************************************************************
  * @file    bsp_usart.h
  * @brief   串口驱动头文件（USART1，115200 8-N-1，接收走 FreeRTOS 队列）
  * @note    野火指南者：PA9 = USART1_TX、PA10 = USART1_RX，经板载 CH340 接 USB。
  *          收：RXNE 中断 → xQueueSendFromISR → 命令任务阻塞取；
  *          发：阻塞等 TXE，一字节约 87us。只有 Task_LOG 会调用发送函数，
  *              天然不会出现两个任务抢串口、字符互相插花的问题。
  ******************************************************************************
  */
#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "queue.h"

#define USART_BAUD_RATE     115200      /* 115200，8 数据位、无校验、1 停止位 */
#define USART_RX_QUEUE_LEN  64          /* 接收队列深度：一屏命令足够，满了丢新字节 */

void          Uart_Init(void);              /* PA9/PA10 + USART1 + 接收中断 + 建队列 */
QueueHandle_t Uart_GetRxQueue(void);        /* 取接收队列句柄 */
void          Uart_SendByte(uint8_t ch);    /* 发一个字节 */
void          Uart_SendString(const char *str); /* 发字符串（以 '\0' 结尾） */
void          Uart_SendUint(uint32_t value);    /* 发十进制无符号整数 */

#endif /* __BSP_USART_H */
