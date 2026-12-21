/**
  ******************************************************************************
  * @file    bsp_i2c_soft.h
  * @brief   Bit-banged I2C master, SCL on PB6, SDA on PB7 (header JP5 pins 1/2).
  ******************************************************************************
  */
#ifndef __BSP_I2C_SOFT_H
#define __BSP_I2C_SOFT_H

#include "stm32f10x.h"

/* the two pins sit on the on-board I2C1 header and are pulled up to 3V3 */
#define I2C_SCL_PORT    GPIOB
#define I2C_SCL_PIN     GPIO_Pin_6
#define I2C_SDA_PORT    GPIOB
#define I2C_SDA_PIN     GPIO_Pin_7
#define I2C_GPIO_CLK    RCC_APB2Periph_GPIOB

void    SoftI2C_Init(void);
uint8_t SoftI2C_WriteBytes(uint8_t addr7, uint8_t reg,
                           const uint8_t *buf, uint8_t len);
uint8_t SoftI2C_ReadBytes(uint8_t addr7, uint8_t reg,
                          uint8_t *buf, uint8_t len);
uint8_t SoftI2C_Probe(uint8_t addr7);

#endif /* __BSP_I2C_SOFT_H */
