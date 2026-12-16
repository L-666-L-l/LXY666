/**
 ******************************************************************************
 * @file    bsp_dht11.h
 * @brief   DHT11 温湿度传感器驱动（单总线，STM32F103 标准外设库）
 *
 * 接线（模块三线版：VCC / GND / DATA）：
 *   VCC -> 3.3V（5V 也可，模块已带板上上拉电阻）
 *   GND -> GND
 *   DATA -> DHT11_DATA_PIN 下方宏定义的引脚
 *
 * 若实际接线与默认引脚不同，只改本文件宏即可，无需改 .c。
 ******************************************************************************
 */
#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/* ====================== 引脚配置（按实际接线修改） ====================== */
#define DHT11_GPIO_PORT        GPIOB
#define DHT11_GPIO_PIN         GPIO_Pin_9
#define DHT11_GPIO_RCC         RCC_APB2Periph_GPIOB
/* ====================================================================== */

/**
 * @brief 初始化 DHT11 数据引脚（空闲为高电平）
 */
void DHT11_Init(void);

/**
 * @brief 读取一次温湿度（阻塞，约 5ms）
 * @param temp  输出：温度（℃，支持负值）
 * @param humi  输出：相对湿度（%RH，0~100）
 * @retval 0 成功；1 无响应；2 校验失败
 */
uint8_t DHT11_Read(int8_t *temp, uint8_t *humi);

/**
 * @brief 毫秒级忙等延时（DWT 实现，供主循环使用）
 */
void delay_ms(uint32_t ms);

#endif /* __BSP_DHT11_H */
