/**
  ******************************************************************************
  * @file    app_pedometer.h
  * @brief   Pedometer application: MPU6050 steps painted on the 3.2" panel.
  ******************************************************************************
  */
#ifndef __APP_PEDOMETER_H
#define __APP_PEDOMETER_H

#include "stm32f10x.h"

/* Runs calibration, waits for the sensor, then never returns. */
void App_Pedometer(uint16_t lcd_id);

#endif /* __APP_PEDOMETER_H */
