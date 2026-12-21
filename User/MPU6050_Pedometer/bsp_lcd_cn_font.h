/**
  ******************************************************************************
  * @file    bsp_lcd_cn_font.h
  * @brief   16x16 Chinese glyph renderer for the pedometer UI.
  *
  *          Only the characters the UI actually prints are stored, which keeps
  *          the table at 10 * 32 = 320 bytes instead of a full 6 kB font.
  *
  *          Glyphs are addressed by enum id, never by a Chinese string literal:
  *          Keil AC5 reads .c files with the local code page, so a literal such
  *          as "计" would be mangled on a machine set to a non GBK locale.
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
    CN_JI = 0,      /* 计  count,     header 1st glyph      */
    CN_BU,          /* 步  step,      header 2nd glyph      */
    CN_QI,          /* 器  device,    header 3rd glyph      */
    CN_JU,          /* 距  distance,  row label 1st glyph   */
    CN_LI2,         /* 离  away,      row label 2nd glyph   */
    CN_KA,          /* 卡  calorie,   row label 1st glyph   */
    CN_LU,          /* 路  road,      row label 2nd glyph   */
    CN_LI3,         /* 里  inside,    row label 3rd glyph   */
    CN_QING,        /* 清  clear,     button 1st glyph      */
    CN_LING,        /* 零  zero,      button 2nd glyph      */
    CN_GLYPH_COUNT
} CnGlyph;

void CN_DrawGlyph(uint16_t x, uint16_t y, CnGlyph id,
                  uint16_t fg, uint16_t bg, uint8_t scale);
uint16_t CN_DrawRun(uint16_t x, uint16_t y, const CnGlyph *ids, uint8_t count,
                    uint16_t fg, uint16_t bg, uint8_t scale);
uint16_t CN_RunWidth(uint8_t count, uint8_t scale);

#endif /* __BSP_LCD_CN_FONT_H */
