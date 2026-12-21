/**
  ******************************************************************************
  * @file    bsp_ili9341_lcd.h
  * @brief   ILI9341 240x320 TFT driver for the Fire "Zhinanzhe" board.
  *
  *          The panel hangs on FSMC bank1 / NE1 with a 16-bit 8080 bus.
  *          A16 is wired to the RS (register select) pin of the module, so the
  *          command and data ports sit 2^17 bytes apart:
  *             command port : 0x60000000  (A16 = 0)
  *             data port    : 0x60020000  (A16 = 1)
  *
  *          Pin map, taken from the board schematic (page 5, JP8 WF3.2LCD):
  *             D0  = PD14   D1  = PD15   D2  = PD0    D3  = PD1
  *             D4  = PE7    D5  = PE8    D6  = PE9    D7  = PE10
  *             D8  = PE11   D9  = PE12   D10 = PE13   D11 = PE14
  *             D12 = PE15   D13 = PD8    D14 = PD9    D15 = PD10
  *             CS  = PD7 (FSMC_NE1)   RD = PD4 (FSMC_NOE)
  *             WR  = PD5 (FSMC_NWE)   RS = PD11 (FSMC_A16)
  *             RST = PE1              BL = PD12, active LOW
  ******************************************************************************
  */
#ifndef __BSP_ILI9341_LCD_H
#define __BSP_ILI9341_LCD_H

#include "stm32f10x.h"

#define LCD_WIDTH           240
#define LCD_HEIGHT          320

#define LCD_CMD_ADDRESS     0x60000000UL
#define LCD_DATA_ADDRESS    0x60020000UL

/* RGB565 colour constants */
#define LCD_COLOR_BLACK     0x0000
#define LCD_COLOR_WHITE     0xFFFF
#define LCD_COLOR_RED       0xF800
#define LCD_COLOR_GREEN     0x07E0
#define LCD_COLOR_BLUE      0x001F
#define LCD_COLOR_YELLOW    0xFFE0
#define LCD_COLOR_CYAN      0x07FF
#define LCD_COLOR_MAGENTA   0xF81F
#define LCD_COLOR_GRAY      0x8410
#define LCD_COLOR_NAVY      0x0010
#define LCD_COLOR_ORANGE    0xFD20
#define LCD_COLOR_LIGHTGRAY 0xC618

/**
  * @brief  Configure GPIO and FSMC, reset the panel and load its registers.
  */
void LCD_Init(void);

/**
  * @brief  Switch the backlight on or off.
  * @param  on : 1 = lit, 0 = dark. The module drives the backlight with an
  *              active LOW input, so 1 writes a low level on PD12.
  */
void LCD_Backlight(uint8_t on);

/**
  * @brief  Read the panel identification register (command 0x04).
  * @retval 0x9341 for an ILI9341, 0x0000 when the bus read fails
  */
uint16_t LCD_ReadID(void);

/**
  * @brief  Define the rectangle every following pixel write lands in.
  */
void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

/**
  * @brief  Low level streaming used by the bitmap font renderers.
  *         Open a w x h window, then push exactly w * h colours into it.
  */
void LCD_StreamBegin(uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/**
  * @brief  Push one pixel into the window opened by LCD_StreamBegin().
  */
void LCD_StreamColor(uint16_t color);

void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void LCD_FillScreen(uint16_t color);
void LCD_DrawHLine(uint16_t x, uint16_t y, uint16_t w, uint16_t color);
void LCD_DrawVLine(uint16_t x, uint16_t y, uint16_t h, uint16_t color);
void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/**
  * @brief  Draw one character.
  * @param  scale : integer zoom, 1 = 5x7, 2 = 10x14, 3 = 15x21
  */
void LCD_DrawChar(uint16_t x, uint16_t y, char ch,
                  uint16_t fg, uint16_t bg, uint8_t scale);

/**
  * @brief  Draw a zero terminated string, characters are folded to upper-case.
  */
void LCD_DrawString(uint16_t x, uint16_t y, const char *str,
                    uint16_t fg, uint16_t bg, uint8_t scale);

/**
  * @brief  Pixel width of a string, excluding the trailing gap.
  */
uint16_t LCD_StringWidth(const char *str, uint8_t scale);

/**
  * @brief  Draw a text string given as Unicode code points.
  *
  *         Unlike LCD_DrawString() this one handles the 16 pixel bitmap font,
  *         so Chinese characters render correctly. The text array must be
  *         terminated by 0. Glyph pitch is one pixel, every character is drawn
  *         on a 16 pixel tall cell.
  */
void LCD_DrawUnicodeText(uint16_t x, uint16_t y, const uint16_t *text,
                         uint16_t fg, uint16_t bg);

/**
  * @brief  Pixel width of a Unicode string in the 16 pixel font.
  */
uint16_t LCD_UnicodeWidth(const uint16_t *text);

#endif /* __BSP_ILI9341_LCD_H */
