/**
  ******************************************************************************
  * @file    bsp_usart.h
  * @brief   串口驱动头文件（USART1，115200 8-N-1）
  * @note    野火指南者：PA9 = USART1_TX、PA10 = USART1_RX，
  *          经板载 CH340 接到 USB，电脑上就是一个 COM 口。
  *          收：RXNE 中断 → 环形缓冲区；发：阻塞等 TXE，一字节约 87us。
  ******************************************************************************
  */
#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

#define USART_BAUD_RATE     115200      /* 串口频率：115200，8 数据位、无校验、1 停止位 */

void    Uart_Init(void);                /* PA9/PA10 + USART1 + 接收中断 */
void    Uart_SendByte(uint8_t ch);      /* 发一个字节 */
void    Uart_SendString(const char *str);   /* 发字符串（以 '\0' 结尾） */
void    Uart_SendUint(uint32_t value);  /* 发十进制无符号整数 */
uint8_t Uart_ReadByte(uint8_t *ch);     /* 取一个收到的字节，1=取到，0=没有 */

#endif /* __BSP_USART_H */