/**
  ******************************************************************************
  * @file    bsp_dht11.h
  * @brief   DHT11 temperature and humidity sensor, single wire bus.
  *
  *          Wiring of the three pin module: VCC to 3.3 V, GND to GND,
  *          DATA to PB9. Change the two macros below for another pin.
  ******************************************************************************
  */
#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

#define DHT11_GPIO_PORT     GPIOB
#define DHT11_GPIO_PIN      GPIO_Pin_9
#define DHT11_GPIO_RCC      RCC_APB2Periph_GPIOB

/**
  * @brief  Configure the data pin, the bus idles high.
  */
void DHT11_Init(void);

/**
  * @brief  Run one conversion, blocking for about 21 ms.
  * @param  temp : temperature in degrees Celsius, negative values supported
  * @param  humi : relative humidity in percent, 0 .. 100
  * @retval 0 = ok, 1 = no response from the sensor, 2 = checksum mismatch
  */
uint8_t DHT11_Read(int8_t *temp, uint8_t *humi);

#endif /* __BSP_DHT11_H */
