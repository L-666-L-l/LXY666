/**
  ******************************************************************************
  * @file    bsp_lcd_font.h
  * @brief   5x7 dot-matrix ASCII font used by the ILI9341 text renderer.
  *
  *          Glyph geometry: 5 pixels wide, 7 pixels tall.
  *          One row is stored in one byte: bit4 is the left-most pixel,
  *          bit0 the right-most pixel.
  *          Supported characters: space, 0-9, A-Z and a few symbols.
  ******************************************************************************
  */
#ifndef __BSP_LCD_FONT_H
#define __BSP_LCD_FONT_H

#include "stm32f10x.h"

#define FONT_GLYPH_W        5
#define FONT_GLYPH_H        7

typedef struct
{
    char    ch;                 /* character code                     */
    uint8_t rows[FONT_GLYPH_H]; /* one byte per row, bit4 = left-most */
} FontGlyph_t;

extern const FontGlyph_t g_font5x7[];
extern const uint8_t     g_font5x7_count;

/**
  * @brief  Look up a glyph by character code.
  * @param  ch : character to find, lower-case is folded to upper-case
  * @retval pointer to the glyph, the space glyph when not found
  */
const FontGlyph_t *Font_Find(char ch);

#endif /* __BSP_LCD_FONT_H */
