/**
 ******************************************************************************
 * @file    bsp_usart.h
 * @brief   USART1 串口初始化（连接 PC 调试助手），115200 8-N-1
 *          TX -> PA9，RX -> PA10
 ******************************************************************************
 */
#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/**
 * @brief 初始化 USART1，按给定波特率配置 8-N-1
 * @param baudrate 波特率，如 115200
 */
void USART1_Init(uint32_t baudrate);

/**
 * @brief 串口发送一个字节（轮询）
 */
void USART1_SendByte(uint8_t byte);

/**
 * @brief 串口发送字符串（轮询）
 */
void USART1_SendString(const char *str);

#endif /* __BSP_USART_H */
