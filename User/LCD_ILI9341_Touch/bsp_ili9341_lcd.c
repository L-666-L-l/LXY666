/**
  ******************************************************************************
  * @file    bsp_ili9341_lcd.c
  * @brief   ILI9341 driver, FSMC bank1 / NE1, 16-bit 8080 parallel bus.
  *
  *          FSMC timing choice (HCLK = 72 MHz, one cycle = 13.9 ns):
  *            ADDSET = 1, DATAST = 4, access mode B.
  *            write cycle = ((1+1) + (4+1)) * 13.9 ns =  97 ns
  *            read  cycle = ((1+1) + (4+1) + 2) * 13.9 ns = 125 ns
  *          The ILI9341 needs at least 66 ns for a write and about 65 ns for a
  *          read, so both margins stay positive while the panel still refreshes
  *          fast enough for a full screen fill in a few milliseconds.
  *          The panel is declared to FSMC as NOR memory with mode B, which is
  *          the configuration the vendor example uses on this board.
  ******************************************************************************
  */
#include "bsp_ili9341_lcd.h"
#include "bsp_lcd_font.h"
#include "bsp_delay.h"

/* the two FSMC ports: A16 low selects a command, A16 high selects data */
#define LCD_CMD   (*(volatile uint16_t *)(LCD_CMD_ADDRESS))
#define LCD_DATA  (*(volatile uint16_t *)(LCD_DATA_ADDRESS))

/* backlight and reset lines, driven as plain GPIO */
#define LCD_BL_ON()    (GPIOD->BRR  = GPIO_Pin_12)   /* module input is active low */
#define LCD_BL_OFF()   (GPIOD->BSRR = GPIO_Pin_12)
#define LCD_RST_LOW()  (GPIOE->BRR  = GPIO_Pin_1)
#define LCD_RST_HIGH() (GPIOE->BSRR = GPIO_Pin_1)

/* ------------------------------- bus access ------------------------------ */
static void LCD_WriteCmd(uint16_t cmd)
{
    LCD_CMD = cmd;
}

static void LCD_WriteData(uint16_t data)
{
    LCD_DATA = data;
}

/* ---------------------------- GPIO and FSMC ------------------------------ */
/**
  * @brief  Configure every pin of the LCD interface.
  */
static void LCD_GpioConfig(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);

    /* FSMC pins are driven by the peripheral, so alternate function push-pull */
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;

    /* control lines on port D: NE1 (PD7), NOE (PD4), NWE (PD5), A16 (PD11) */
    gpio.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_11;
    GPIO_Init(GPIOD, &gpio);

    /* data lines on port D: D2 = PD0, D3 = PD1, D13 = PD8,
       D14 = PD9, D15 = PD10, D0 = PD14, D1 = PD15                    */
    gpio.GPIO_Pin = GPIO_Pin_0  | GPIO_Pin_1  | GPIO_Pin_8  | GPIO_Pin_9
                  | GPIO_Pin_10 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOD, &gpio);

    /* data lines on port E: D4 .. D12 = PE7 .. PE15 */
    gpio.GPIO_Pin = GPIO_Pin_7  | GPIO_Pin_8  | GPIO_Pin_9  | GPIO_Pin_10
                  | GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14
                  | GPIO_Pin_15;
    GPIO_Init(GPIOE, &gpio);

    /* reset (PE1) and backlight (PD12) are ordinary outputs */
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;

    gpio.GPIO_Pin = GPIO_Pin_1;
    GPIO_Init(GPIOE, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_12;
    GPIO_Init(GPIOD, &gpio);

    LCD_BL_OFF();
    LCD_RST_HIGH();
}

/**
  * @brief  Program bank1 / NE1 as a 16-bit asynchronous NOR memory.
  */
static void LCD_FsmcConfig(void)
{
    FSMC_NORSRAMInitTypeDef       init;
    FSMC_NORSRAMTimingInitTypeDef timing;

    timing.FSMC_AddressSetupTime      = 0x01;   /* ADDSET */
    timing.FSMC_AddressHoldTime       = 0x00;
    timing.FSMC_DataSetupTime         = 0x04;   /* DATAST */
    timing.FSMC_BusTurnAroundDuration = 0x00;
    timing.FSMC_CLKDivision           = 0x00;
    timing.FSMC_DataLatency           = 0x00;
    timing.FSMC_AccessMode            = FSMC_AccessMode_B;

    init.FSMC_Bank                  = FSMC_Bank1_NORSRAM1;
    init.FSMC_DataAddressMux        = FSMC_DataAddressMux_Disable;
    init.FSMC_MemoryType            = FSMC_MemoryType_NOR;
    init.FSMC_MemoryDataWidth        = FSMC_MemoryDataWidth_16b;
    init.FSMC_BurstAccessMode       = FSMC_BurstAccessMode_Disable;
    init.FSMC_AsynchronousWait      = FSMC_AsynchronousWait_Disable;
    init.FSMC_WaitSignalPolarity    = FSMC_WaitSignalPolarity_Low;
    init.FSMC_WrapMode              = FSMC_WrapMode_Disable;
    init.FSMC_WaitSignalActive      = FSMC_WaitSignalActive_BeforeWaitState;
    init.FSMC_WriteOperation        = FSMC_WriteOperation_Enable;
    init.FSMC_WaitSignal            = FSMC_WaitSignal_Disable;
    init.FSMC_ExtendedMode          = FSMC_ExtendedMode_Disable;
    init.FSMC_WriteBurst            = FSMC_WriteBurst_Disable;
    init.FSMC_ReadWriteTimingStruct = &timing;
    init.FSMC_WriteTimingStruct     = &timing;

    FSMC_NORSRAMInit(&init);
    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);
}

/* ------------------------------- panel reset ----------------------------- */
/**
  * @brief  Hardware reset pulse, ILI9341 needs 120 ms before it accepts commands.
  */
static void LCD_HardwareReset(void)
{
    LCD_RST_HIGH();
    Delay_ms(5);
    LCD_RST_LOW();
    Delay_ms(20);
    LCD_RST_HIGH();
    Delay_ms(120);
}

/* --------------------------- initialisation table ------------------------- */
/**
  * @brief  Vendor recommended power up sequence for the 3.2 inch module.
  */
static void LCD_RegInit(void)
{
    /* power control A */
    LCD_WriteCmd(0xCF);
    LCD_WriteData(0x00);
    LCD_WriteData(0xC1);
    LCD_WriteData(0x30);

    /* power control B */
    LCD_WriteCmd(0xED);
    LCD_WriteData(0x64);
    LCD_WriteData(0x03);
    LCD_WriteData(0x12);
    LCD_WriteData(0x81);

    /* driver timing control A */
    LCD_WriteCmd(0xE8);
    LCD_WriteData(0x85);
    LCD_WriteData(0x00);
    LCD_WriteData(0x78);

    /* power on sequence control */
    LCD_WriteCmd(0xCB);
    LCD_WriteData(0x39);
    LCD_WriteData(0x2C);
    LCD_WriteData(0x00);
    LCD_WriteData(0x34);
    LCD_WriteData(0x02);

    /* pump ratio control */
    LCD_WriteCmd(0xF7);
    LCD_WriteData(0x20);

    /* driver timing control B */
    LCD_WriteCmd(0xEA);
    LCD_WriteData(0x00);
    LCD_WriteData(0x00);

    /* power control 1 */
    LCD_WriteCmd(0xC0);
    LCD_WriteData(0x23);

    /* power control 2 */
    LCD_WriteCmd(0xC1);
    LCD_WriteData(0x10);

    /* VCOM control 1 */
    LCD_WriteCmd(0xC5);
    LCD_WriteData(0x3E);
    LCD_WriteData(0x28);

    /* VCOM control 2 */
    LCD_WriteCmd(0xC7);
    LCD_WriteData(0x86);

    /* frame rate control, about 70 Hz */
    LCD_WriteCmd(0xB1);
    LCD_WriteData(0x00);
    LCD_WriteData(0x18);

    /* display function control */
    LCD_WriteCmd(0xB6);
    LCD_WriteData(0x08);
    LCD_WriteData(0x82);
    LCD_WriteData(0x27);

    /* 3 gamma function disabled */
    LCD_WriteCmd(0xF2);
    LCD_WriteData(0x00);

    /* gamma curve 1 */
    LCD_WriteCmd(0x26);
    LCD_WriteData(0x01);

    /* positive gamma correction */
    LCD_WriteCmd(0xE0);
    LCD_WriteData(0x0F);
    LCD_WriteData(0x31);
    LCD_WriteData(0x2B);
    LCD_WriteData(0x0C);
    LCD_WriteData(0x0E);
    LCD_WriteData(0x08);
    LCD_WriteData(0x4E);
    LCD_WriteData(0xF1);
    LCD_WriteData(0x37);
    LCD_WriteData(0x07);
    LCD_WriteData(0x10);
    LCD_WriteData(0x03);
    LCD_WriteData(0x0E);
    LCD_WriteData(0x09);
    LCD_WriteData(0x00);

    /* negative gamma correction */
    LCD_WriteCmd(0xE1);
    LCD_WriteData(0x00);
    LCD_WriteData(0x0E);
    LCD_WriteData(0x14);
    LCD_WriteData(0x03);
    LCD_WriteData(0x11);
    LCD_WriteData(0x07);
    LCD_WriteData(0x31);
    LCD_WriteData(0xC1);
    LCD_WriteData(0x48);
    LCD_WriteData(0x08);
    LCD_WriteData(0x0F);
    LCD_WriteData(0x0C);
    LCD_WriteData(0x31);
    LCD_WriteData(0x36);
    LCD_WriteData(0x0F);

    /* memory access control: column mirrored, BGR order, portrait */
    LCD_WriteCmd(0x36);
    LCD_WriteData(0x48);

    /* 16 bit RGB565 pixel format */
    LCD_WriteCmd(0x3A);
    LCD_WriteData(0x55);

    /* leave sleep mode, the oscillator needs 120 ms to settle */
    LCD_WriteCmd(0x11);
    Delay_ms(120);

    /* display on */
    LCD_WriteCmd(0x29);
    Delay_ms(20);
}

/* -------------------------------- public API ----------------------------- */
/**
  * @brief  Bring the panel from reset to a ready display.
  */
void LCD_Init(void)
{
    LCD_GpioConfig();
    LCD_FsmcConfig();
    LCD_HardwareReset();
    LCD_RegInit();
}

/**
  * @brief  Switch the backlight on or off.
  * @param  on : 1 = lit, 0 = dark, the module input is active low
  */
void LCD_Backlight(uint8_t on)
{
    if (on)
    {
        LCD_BL_ON();
    }
    else
    {
        LCD_BL_OFF();
    }
}

/**
  * @brief  Read the panel identification register.
  *
  *         Command 0x04 makes the panel send three bytes: 0x00, 0x93, 0x41.
  *         A 16-bit bus therefore reads 0x0093 first and 0x41xx second, so the
  *         two halves are recombined into 0x9341. The very first read after
  *         the command returns stale bus data and is thrown away.
  */
uint16_t LCD_ReadID(void)
{
    uint16_t word_lo;
    uint16_t word_hi;

    LCD_WriteCmd(0x04);

    (void)LCD_DATA;             /* stale sample */
    word_lo = LCD_DATA;
    word_hi = LCD_DATA;

    return (uint16_t)(((word_lo & 0x00FFU) << 8) | ((word_hi >> 8) & 0x00FFU));
}

/**
  * @brief  Open the drawing window used by all following pixel writes.
  */
void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    LCD_WriteCmd(0x2A);
    LCD_WriteData(x0);
    LCD_WriteData(x1);

    LCD_WriteCmd(0x2B);
    LCD_WriteData(y0);
    LCD_WriteData(y1);

    LCD_WriteCmd(0x2C);
}

/**
  * @brief  Open a window for the bitmap renderers.
  */
void LCD_StreamBegin(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    LCD_SetWindow(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
}

/**
  * @brief  Push one colour into the open window.
  */
void LCD_StreamColor(uint16_t color)
{
    LCD_DATA = color;
}

void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }

    LCD_SetWindow(x, y, x, y);
    LCD_WriteData(color);
}

/**
  * @brief  Fill a rectangle, clipped to the panel area.
  */
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t total;

    if ((w == 0U) || (h == 0U) || (x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }

    if (((uint32_t)x + w) > LCD_WIDTH)
    {
        w = (uint16_t)(LCD_WIDTH - x);
    }
    if (((uint32_t)y + h) > LCD_HEIGHT)
    {
        h = (uint16_t)(LCD_HEIGHT - y);
    }

    LCD_SetWindow(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));

    total = (uint32_t)w * (uint32_t)h;
    while (total-- != 0U)
    {
        LCD_WriteData(color);
    }
}

void LCD_FillScreen(uint16_t color)
{
    LCD_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

void LCD_DrawHLine(uint16_t x, uint16_t y, uint16_t w, uint16_t color)
{
    LCD_FillRect(x, y, w, 1, color);
}

void LCD_DrawVLine(uint16_t x, uint16_t y, uint16_t h, uint16_t color)
{
    LCD_FillRect(x, y, 1, h, color);
}

void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if ((w == 0U) || (h == 0U))
    {
        return;
    }

    LCD_DrawHLine(x, y, w, color);
    LCD_DrawHLine(x, (uint16_t)(y + h - 1U), w, color);
    LCD_DrawVLine(x, y, h, color);
    LCD_DrawVLine((uint16_t)(x + w - 1U), y, h, color);
}

/**
  * @brief  Draw one character with an integer zoom factor.
  */
void LCD_DrawChar(uint16_t x, uint16_t y, char ch,
                  uint16_t fg, uint16_t bg, uint8_t scale)
{
    const FontGlyph_t *glyph;
    uint16_t color;
    uint8_t  row;
    uint8_t  col;
    uint8_t  dy;
    uint8_t  dx;

    if (scale == 0U)
    {
        scale = 1U;
    }

    glyph = Font_Find(ch);

    if (((uint32_t)x + (FONT_GLYPH_W * scale)) > LCD_WIDTH)
    {
        return;
    }
    if (((uint32_t)y + (FONT_GLYPH_H * scale)) > LCD_HEIGHT)
    {
        return;
    }

    LCD_SetWindow(x, y,
                  (uint16_t)(x + (FONT_GLYPH_W * scale) - 1U),
                  (uint16_t)(y + (FONT_GLYPH_H * scale) - 1U));

    for (row = 0; row < FONT_GLYPH_H; row++)
    {
        for (dy = 0; dy < scale; dy++)
        {
            for (col = 0; col < FONT_GLYPH_W; col++)
            {
                color = ((glyph->rows[row] & (uint8_t)(0x10U >> col)) != 0U) ? fg : bg;

                for (dx = 0; dx < scale; dx++)
                {
                    LCD_WriteData(color);
                }
            }
        }
    }
}

/**
  * @brief  Draw a zero terminated string.
  */
void LCD_DrawString(uint16_t x, uint16_t y, const char *str,
                    uint16_t fg, uint16_t bg, uint8_t scale)
{
    uint16_t cursor = x;

    if (scale == 0U)
    {
        scale = 1U;
    }

    while (*str != '\0')
    {
        if (((uint32_t)cursor + (FONT_GLYPH_W * scale)) > LCD_WIDTH)
        {
            break;
        }

        LCD_DrawChar(cursor, y, *str, fg, bg, scale);

        cursor = (uint16_t)(cursor + ((FONT_GLYPH_W + 1U) * scale));
        str++;
    }
}

/**
  * @brief  Pixel width of a string.
  */
uint16_t LCD_StringWidth(const char *str, uint8_t scale)
{
    uint16_t len = 0;

    if (scale == 0U)
    {
        scale = 1U;
    }

    while (*str != '\0')
    {
        len++;
        str++;
    }

    return (uint16_t)(len * ((FONT_GLYPH_W + 1U) * scale));
}
