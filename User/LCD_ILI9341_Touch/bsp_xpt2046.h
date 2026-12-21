/**
  ******************************************************************************
  * @file    bsp_xpt2046.h
  * @brief   XPT2046 resistive touch controller, bit-banged SPI.
  *
  *          Pin map, taken from the board schematic (page 5, JP8 WF3.2LCD,
  *          the module ties these nets to LCD_TP):
  *             DCLK   = PE0     DIN (MOSI) = PE2
  *             DOUT   = PE3     CS#        = PD13
  *             PENIRQ = PE4, low level means the panel is touched
  *
  *          The controller is not wired to a hardware SPI peripheral, so the
  *          transfers are generated in software. PENIRQ is read as a level and
  *          never used as an interrupt source: the contact bounce of a
  *          resistive panel would fire a burst of edges on every touch.
  ******************************************************************************
  */
#ifndef __BSP_XPT2046_H
#define __BSP_XPT2046_H

#include "stm32f10x.h"

/* control bytes: start bit, channel select, 12 bit differential mode */
#define XPT2046_CMD_X       0x90U
#define XPT2046_CMD_Y       0xD0U

/**
  * @brief  Configure the five touch pins.
  */
void TP_Init(void);

/**
  * @brief  Panel state from the PENIRQ line.
  * @retval 1 = touched, 0 = released
  */
uint8_t TP_IsPressed(void);

/**
  * @brief  Raw X conversion result filtered by a 5 sample median.
  * @retval 0 .. 4095
  */
uint16_t TP_ReadX(void);

/**
  * @brief  Raw Y conversion result filtered by a 5 sample median.
  * @retval 0 .. 4095
  */
uint16_t TP_ReadY(void);

/**
  * @brief  Read one filtered coordinate pair.
  * @param  x : raw X, valid when 1 is returned
  * @param  y : raw Y, valid when 1 is returned
  * @retval 1 = a valid sample was taken, 0 = the panel is released
  */
uint8_t TP_GetRaw(uint16_t *x, uint16_t *y);

#endif /* __BSP_XPT2046_H */
