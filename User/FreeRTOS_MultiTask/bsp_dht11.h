/**
 ******************************************************************************
 * @file    bsp_dht11.h
 * @brief   DHT11 温湿度传感器驱动（单总线，STM32F103 标准外设库）
 *
 * 接线（模块三线版：VCC / GND / DATA）：
 *   VCC  -> 3.3V（5V 也可，模块已带板上上拉电阻）
 *   GND  -> GND
 *   DATA -> PB9（下方宏定义，接别的脚只改这里）
 *
 * ★ FreeRTOS 下使用注意：
 *   本驱动靠 DWT 周期计数器做微秒级忙等，读一次约 21ms，这段时间不能被打断，
 *   否则位时序错、数据必错。所以调用方必须满足两条之一：
 *     1) 调用它的任务优先级最高（本例 Task_DHT11 = 5）；
 *     2) 或用 vTaskSuspendAll() / xTaskResumeAll() 把调度器挂起再读（本例这样做）。
 *   千万不要在中断里、或优先级低于别的长任务时直接调 DHT11_Read()。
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
 * @brief 读取一次温湿度（阻塞约 21ms，含 18ms 起始信号）
 * @param temp  输出：温度（℃，支持负值）
 * @param humi  输出：相对湿度（%RH，0~100）
 * @retval 0 成功；1 无响应；2 校验失败
 */
uint8_t DHT11_Read(int8_t *temp, uint8_t *humi);

#endif /* __BSP_DHT11_H */
