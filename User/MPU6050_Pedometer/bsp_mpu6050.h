/**
  ******************************************************************************
  * @file    bsp_mpu6050.h
  * @brief   MPU6050 accelerometer driver, SCL = PB6, SDA = PB7, address 0x68.
  ******************************************************************************
  */
#ifndef __BSP_MPU6050_H
#define __BSP_MPU6050_H

#include "stm32f10x.h"

/* start up status codes returned by MPU6050_Init */
#define MPU_OK              0U
#define MPU_ERR_NO_DEVICE   1U   /* nothing acknowledges on the bus         */
#define MPU_ERR_BAD_ID      2U   /* 0x75 is not 0x68, wrong chip or clone   */

uint8_t MPU6050_Init(void);
uint8_t MPU6050_ReadAccelRaw(int16_t *ax, int16_t *ay, int16_t *az);
uint8_t MPU6050_WhoAmI(void);

#endif /* __BSP_MPU6050_H */
