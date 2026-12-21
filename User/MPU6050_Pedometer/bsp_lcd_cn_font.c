/**
  ******************************************************************************
  * @file    bsp_lcd_cn_font.c
  * @brief   16x16 Chinese glyph table and renderer for the pedometer UI.
  *
  *          Rasterised from SimSun at 16 px with grid fitting on, so every
  *          pixel lands on the integer grid and no grey fringe reaches the
  *          panel. Table order must match the CnGlyph enum in the header.
  ******************************************************************************
  */
#include "bsp_lcd_cn_font.h"
#include "bsp_ili9341_lcd.h"

/* one row per entry, bit15 = left-most pixel */
static const uint16_t g_cn_glyphs[CN_GLYPH_COUNT][CN_GLYPH_H] =
{
    { 0x0040, 0x2040, 0x1040, 0x1040, 0x0040, 0x0040, 0xF7FE, 0x1040,
      0x1040, 0x1040, 0x1040, 0x1040, 0x1440, 0x1840, 0x1040, 0x0040 },   /* 0  JI (count) */
    { 0x0100, 0x0100, 0x11F8, 0x1100, 0x1100, 0x1100, 0xFFFE, 0x0100,
      0x0100, 0x1108, 0x1110, 0x2120, 0x40C0, 0x0300, 0x1C00, 0xE000 },   /* 1  BU (step) */
    { 0x0000, 0x3E7C, 0x2244, 0x2244, 0x3E7C, 0x0120, 0x0110, 0xFFFE,
      0x0280, 0x0C60, 0x3018, 0xC006, 0x3E7C, 0x2244, 0x2244, 0x3E7C },   /* 2  QI (device) */
    { 0x0000, 0x7DFE, 0x4500, 0x4500, 0x4500, 0x7DFC, 0x1104, 0x1104,
      0x5D04, 0x5104, 0x51FC, 0x5100, 0x5D00, 0xE100, 0x01FE, 0x0000 },   /* 3  JU (distance) */
    { 0x0200, 0x0100, 0xFFFE, 0x0000, 0x1450, 0x1390, 0x1450, 0x1FF0,
      0x0100, 0x7FFC, 0x4204, 0x4444, 0x4FE4, 0x4424, 0x4014, 0x4008 },   /* 4  LI2 (away) */
    { 0x0200, 0x0200, 0x03F8, 0x0200, 0x0200, 0x0200, 0xFFFE, 0x0200,
      0x0200, 0x0240, 0x0220, 0x0210, 0x0208, 0x0200, 0x0200, 0x0200 },   /* 5  KA (calorie) */
    { 0x0040, 0x7C40, 0x4478, 0x4488, 0x4550, 0x7C20, 0x1050, 0x1088,
      0x1106, 0x5CF8, 0x5088, 0x5088, 0x5088, 0x5C88, 0xE0F8, 0x0088 },   /* 6  LU (road) */
    { 0x0000, 0x3FF8, 0x2108, 0x2108, 0x3FF8, 0x2108, 0x2108, 0x3FF8,
      0x0100, 0x0100, 0x3FF8, 0x0100, 0x0100, 0x0100, 0xFFFE, 0x0000 },   /* 7  LI3 (inside) */
    { 0x0040, 0x2040, 0x17FC, 0x1040, 0x83F8, 0x4040, 0x47FE, 0x1000,
      0x13F8, 0x2208, 0xE3F8, 0x2208, 0x23F8, 0x2208, 0x2228, 0x0210 },   /* 8  QING (clear) */
    { 0x3FF8, 0x0100, 0x7FFE, 0x4102, 0x9D74, 0x0100, 0x1D70, 0x0280,
      0x0C60, 0x3218, 0xC106, 0x1FE0, 0x0020, 0x0640, 0x0180, 0x0040 }   /* 9  LING (zero) */
};

/**
  * @brief  Draw one glyph, row by row, straight into one window.
  */
void CN_DrawGlyph(uint16_t x, uint16_t y, CnGlyph id,
                  uint16_t fg, uint16_t bg, uint8_t scale)
{
    const uint16_t *rows;
    uint16_t color;
    uint8_t  row;
    uint8_t  col;
    uint8_t  dx;
    uint8_t  dy;

    if ((uint32_t)id >= CN_GLYPH_COUNT)
    {
        return;
    }

    if (scale == 0U)
    {
        scale = 1U;
    }

    if ((uint32_t)x + (CN_GLYPH_W * scale) > LCD_WIDTH)
    {
        return;
    }
    if ((uint32_t)y + (CN_GLYPH_H * scale) > LCD_HEIGHT)
    {
        return;
    }

    rows = g_cn_glyphs[id];

    LCD_StreamBegin(x, y, (uint16_t)(CN_GLYPH_W * scale), (uint16_t)(CN_GLYPH_H * scale));

    for (row = 0; row < CN_GLYPH_H; row++)
    {
        for (dy = 0; dy < scale; dy++)
        {
            for (col = 0; col < CN_GLYPH_W; col++)
            {
                color = ((rows[row] & (uint16_t)(0x8000U >> col)) != 0U) ? fg : bg;

                for (dx = 0; dx < scale; dx++)
                {
                    LCD_StreamColor(color);
                }
            }
        }
    }
}

/**
  * @brief  Draw a run of glyphs.
  * @retval pixel width of the run
  */
uint16_t CN_DrawRun(uint16_t x, uint16_t y, const CnGlyph *ids, uint8_t count,
                    uint16_t fg, uint16_t bg, uint8_t scale)
{
    uint16_t cursor = x;
    uint8_t  i;

    if (scale == 0U)
    {
        scale = 1U;
    }

    for (i = 0; i < count; i++)
    {
        CN_DrawGlyph(cursor, y, ids[i], fg, bg, scale);
        cursor = (uint16_t)(cursor + (CN_GLYPH_W * scale));
    }

    return (uint16_t)(count * CN_GLYPH_W * scale);
}

/**
  * @brief  Pixel width of a run.
  */
uint16_t CN_RunWidth(uint8_t count, uint8_t scale)
{
    if (scale == 0U)
    {
        scale = 1U;
    }

    return (uint16_t)(count * CN_GLYPH_W * scale);
}
