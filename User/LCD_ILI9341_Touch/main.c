/**
  ******************************************************************************
  * @file    main.c
  * @brief   Entry point: TFT plus touch plus DHT11 monitor.
  *
  *          Start order:
  *            1. SysTick and DWT time base, every driver needs it
  *            2. LCD: GPIO, FSMC, panel reset, register table, backlight.
  *               The backlight input of this module is active low
  *            3. Touch: XPT2046 pins, independent of the FSMC pins
  *            4. DHT11: one idle high data pin on PB9
  *            5. Read the panel ID, then hand over to the interface
  *
  *          Board: Fire "Zhinanzhe" (STM32F103ZET6) with the 3.2 inch
  *          ILI9341 module, 240x320, 16-bit 8080 bus on FSMC NE1.
  ******************************************************************************
  */
#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_ili9341_lcd.h"
#include "bsp_xpt2046.h"
#include "bsp_dht11.h"
#include "app_ui.h"

int main(void)
{
    uint16_t lcd_id;

    Delay_Init();

    LCD_Init();
    LCD_Backlight(1);

    /* the panel needs a moment before it answers a bus read */
    Delay_ms(80);

    TP_Init();
    DHT11_Init();

    /* 0X9341 means the bus read path works, 0X0000 points at FSMC timing */
    lcd_id = LCD_ReadID();

    App_Run(lcd_id);

    while (1)
    {
        /* the interface never returns */
    }
}
