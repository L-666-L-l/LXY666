/**
  ******************************************************************************
  * @file    main.c
  * @brief   Entry point: MPU6050 step counter on the 3.2 inch TFT.
  *
  *          Start order:
  *            1. SysTick and DWT time base, every driver needs it
  *            2. LCD: GPIO, FSMC, panel reset, register table, backlight.
  *               The backlight input of this module is active low
  *            3. Touch: XPT2046 pins, independent of the FSMC pins
  *            4. Read the panel ID, then hand over to the application,
  *               which calibrates the touch panel and brings up the sensor
  *
  *          Wiring for the sensor (module breakout to header JP5):
  *              VCC -> 3V3, GND -> GND, SCL -> PB6 (pin 1), SDA -> PB7 (pin 2)
  *
  *          Board: Fire "Zhinanzhe" (STM32F103ZET6) with the 3.2 inch
  *          ILI9341 module, 240x320, 16-bit 8080 bus on FSMC NE1.
  ******************************************************************************
  */
#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_ili9341_lcd.h"
#include "bsp_xpt2046.h"
#include "app_pedometer.h"

int main(void)
{
    uint16_t lcd_id;

    Delay_Init();

    LCD_Init();
    LCD_Backlight(1);

    /* the panel needs a moment before it answers a bus read */
    Delay_ms(80);

    TP_Init();

    /* 0X9341 means the bus read path works, 0X0000 points at FSMC timing */
    lcd_id = LCD_ReadID();

    /* never returns: calibration, sensor handshake, then the step loop */
    App_Pedometer(lcd_id);

    while (1)
    {
    }
}
