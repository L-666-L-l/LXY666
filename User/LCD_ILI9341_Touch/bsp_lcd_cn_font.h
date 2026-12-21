/**
  ******************************************************************************
  * @file    bsp_lcd_cn_font.h
  * @brief   16x16 bitmap font for the handful of Chinese characters this demo
  *          needs. Only the used glyphs are stored, which keeps the table at
  *          17 * 32 = 544 bytes instead of the ~280 KB a full GB2312 font would
  *          take.
  *
  *          Why an enum instead of Chinese string literals:
  *          the source files are UTF-8 while Keil AC5 reads them in the local
  *          code page, so a Chinese literal inside a .c file would be turned
  *          into mojibake. Referring to glyphs by identifier avoids that
  *          entirely, the bitmap itself is pure data.
  *
  *          Each row is 16 bits, bit15 is the left-most pixel.
  ******************************************************************************
  */
#ifndef __BSP_LCD_CN_FONT_H
#define __BSP_LCD_CN_FONT_H

#include "stm32f10x.h"

#define CN_GLYPH_W      16
#define CN_GLYPH_H      16

/* glyph order matches the table in bsp_lcd_cn_font.c */
typedef enum
{
    CN_XING = 0,    /* name label,  1st character */
    CN_MING,        /* name label,  2nd character */
    CN_BAN,         /* class label, 1st character */
    CN_JI,          /* class label, 2nd character */
    CN_XUE,         /* id label,    1st character */
    CN_HAO,         /* id label,    2nd character */
    CN_LIU,         /* surname of the student     */
    CN_HANG,        /* given name,  2nd character  */
    CN_YU,          /* given name,  3rd character  */
    CN_YING,        /* class name   application   */
    CN_YONG,        /* class name   use           */
    CN_WU,          /* class name   physics       */
    CN_LI,          /* class name   science       */
    CN_YI,          /* class name   one           */
    CN_WEN,         /* temperature label          */
    CN_DU,          /* degree, also class label   */
    CN_SHI,         /* humidity label             */
    CN_JIAN,        /* monitor, header 4th glyph  */
    CN_CE,          /* monitor, header 5th glyph  */
    CN_GUAN,        /* about, button 1st glyph    */
    CN_YU2,         /* about, button 2nd glyph    */
    CN_GLYPH_COUNT
} CnGlyph;

/**
  * @brief  Draw one glyph.
  * @param  scale : 1 = 16x16, 2 = 32x32
  */
void CN_DrawGlyph(uint16_t x, uint16_t y, CnGlyph id,
                  uint16_t fg, uint16_t bg, uint8_t scale);

/**
  * @brief  Draw a run of glyphs left to right.
  * @retval pixel width of the run, glyph advance included
  */
uint16_t CN_DrawRun(uint16_t x, uint16_t y, const CnGlyph *ids, uint8_t count,
                    uint16_t fg, uint16_t bg, uint8_t scale);

/**
  * @brief  Pixel width of a run of glyphs.
  */
uint16_t CN_RunWidth(uint8_t count, uint8_t scale);

#endif /* __BSP_LCD_CN_FONT_H */
