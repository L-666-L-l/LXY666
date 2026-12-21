/**
  ******************************************************************************
  * @file    app_ui.c
  * @brief   Two page interface for the 3.2 inch TFT and the touch panel.
  *
  *          Page 1, monitor: temperature and humidity from the DHT11, refreshed
  *          every two seconds, plus an ABOUT button in the lower area.
  *          Page 2, about: name, class and student number, plus a BACK button.
  *
  *          Layout follows the reference photo: mauve header strip with a
  *          centred title, pale body, red labels on the left and dark blue
  *          values, white buttons with a dark frame at the bottom.
  ******************************************************************************
  */
#include "app_ui.h"
#include "bsp_ili9341_lcd.h"
#include "bsp_lcd_font.h"
#include "bsp_lcd_cn_font.h"
#include "bsp_xpt2046.h"
#include "bsp_dht11.h"
#include "bsp_delay.h"

/* ------------------------------ palette --------------------------------- */
#define COL_HEADER      0xC4D4      /* mauve strip, like the reference page   */
#define COL_BODY        0xDF9E      /* pale cyan body                         */
#define COL_LABEL       0xF800      /* red label text                         */
#define COL_VALUE       0x0010      /* dark blue value text                   */
#define COL_TITLE       0x0000
#define COL_BUTTON_FG   0x0000
#define COL_BUTTON_BG   0xFFFF

/* ------------------------------ geometry -------------------------------- */
#define HEADER_H        46
#define BTN_H           40
#define BTN_Y           246

/* reading fields: left edge, top of each value, clear box width */
#define VAL_X           100
#define VAL_W           140
#define VAL_TEMP_Y      85
#define VAL_HUMI_Y      149

/* ------------------------------ page state ------------------------------ */
typedef enum
{
    PAGE_MONITOR = 0,
    PAGE_ABOUT
} PageId;

static PageId  s_page = PAGE_MONITOR;
static uint16_t s_lcd_id = 0;

/* --------------------------- calibration state --------------------------- */
typedef struct
{
    int32_t x_min;
    int32_t x_max;
    int32_t y_min;
    int32_t y_max;
} TouchCalib_t;

static TouchCalib_t s_calib = { 250, 3750, 250, 3750 };

/* --------------------------- student information ------------------------ */
/* class name "24" followed by six glyphs, "application physics class one" */
static const CnGlyph s_class_glyphs[6] =
{
    CN_YING, CN_YONG, CN_WU, CN_LI, CN_YI, CN_BAN
};

static const CnGlyph s_name_glyphs[3]  = { CN_LIU, CN_HANG, CN_YU };
static const CnGlyph s_label_name[2]   = { CN_XING, CN_MING };
static const CnGlyph s_label_class[2]  = { CN_BAN, CN_JI };
static const CnGlyph s_label_id[2]     = { CN_XUE, CN_HAO };
static const CnGlyph s_label_temp[2]   = { CN_WEN, CN_DU };
static const CnGlyph s_label_humi[2]   = { CN_SHI, CN_DU };

/* page titles and captions drawn from glyph runs */
static const CnGlyph s_title_monitor[5] = { CN_WEN, CN_SHI, CN_DU, CN_JIAN, CN_CE };
static const CnGlyph s_caption_about[2] = { CN_GUAN, CN_YU2 };

#define STUDENT_ID_TEXT     "249051191027"

/* ------------------------------ text helpers ---------------------------- */
/**
  * @brief  Append a string through a moving cursor.
  */
static void StrAppend(char **cursor, const char *text)
{
    while (*text != '\0')
    {
        **cursor = *text;
        (*cursor)++;
        text++;
    }
    **cursor = '\0';
}

/**
  * @brief  Append a signed decimal number.
  */
static void StrAppendInt(char **cursor, int32_t value)
{
    char    digits[12];
    uint8_t count = 0;
    uint32_t magnitude;

    if (value < 0)
    {
        **cursor = '-';
        (*cursor)++;
        magnitude = (uint32_t)(-value);
    }
    else
    {
        magnitude = (uint32_t)value;
    }

    if (magnitude == 0U)
    {
        digits[count++] = '0';
    }

    while (magnitude != 0U)
    {
        digits[count++] = (char)('0' + (magnitude % 10U));
        magnitude /= 10U;
    }

    while (count > 0U)
    {
        count--;
        **cursor = digits[count];
        (*cursor)++;
    }

    **cursor = '\0';
}

/**
  * @brief  Draw a CJK label followed by a colon.
  */
static void DrawCjkLabel(uint16_t x, uint16_t y, const CnGlyph *ids, uint8_t count)
{
    uint16_t width = CN_DrawRun(x, y, ids, count, COL_LABEL, COL_BODY, 1);

    LCD_DrawString((uint16_t)(x + width + 2U), (uint16_t)(y + 5U), ":",
                   COL_LABEL, COL_BODY, 1);
}

/**
  * @brief  Draw a white button with a dark frame and a centred caption.
  */
static void DrawButton(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                       const char *caption, uint8_t scale)
{
    uint16_t text_w = LCD_StringWidth(caption, scale);
    uint16_t text_h = (uint16_t)((FONT_GLYPH_H + 1U) * scale);
    uint16_t tx;
    uint16_t ty;

    LCD_FillRect(x, y, w, h, COL_BUTTON_BG);
    LCD_DrawRect(x, y, w, h, COL_VALUE);
    LCD_DrawRect((uint16_t)(x + 1U), (uint16_t)(y + 1U),
                 (uint16_t)(w - 2U), (uint16_t)(h - 2U), COL_VALUE);

    tx = (uint16_t)(x + ((w - text_w) / 2U));
    ty = (uint16_t)(y + ((h - text_h) / 2U));

    LCD_DrawString(tx, ty, caption, COL_BUTTON_FG, COL_BUTTON_BG, scale);
}

/**
  * @brief  White button with a dark frame and a centred Chinese caption.
  */
static void DrawCjkButton(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          const CnGlyph *ids, uint8_t count)
{
    uint16_t text_w = CN_RunWidth(count, 1);
    uint16_t tx = (uint16_t)(x + ((w - text_w) / 2U));
    uint16_t ty = (uint16_t)(y + ((h - CN_GLYPH_H) / 2U));

    LCD_FillRect(x, y, w, h, COL_BUTTON_BG);
    LCD_DrawRect(x, y, w, h, COL_VALUE);
    LCD_DrawRect((uint16_t)(x + 1U), (uint16_t)(y + 1U),
                 (uint16_t)(w - 2U), (uint16_t)(h - 2U), COL_VALUE);

    CN_DrawRun(tx, ty, ids, count, COL_BUTTON_FG, COL_BUTTON_BG, 1);
}

/* ------------------------------ page drawing ---------------------------- */
/**
  * @brief  Mauve header strip with a centred ASCII title.
  */
static void DrawHeader(const char *title, uint8_t scale)
{
    uint16_t width = LCD_StringWidth(title, scale);
    uint16_t x = (uint16_t)((LCD_WIDTH - width) / 2U);
    uint16_t y = (uint16_t)((HEADER_H - ((FONT_GLYPH_H + 1U) * scale)) / 2U);

    LCD_FillRect(0, 0, LCD_WIDTH, HEADER_H, COL_HEADER);
    LCD_DrawString(x, y, title, COL_TITLE, COL_HEADER, scale);
}

/**
  * @brief  Mauve header strip with a centred run of Chinese glyphs.
  */
static void DrawCjkHeader(const CnGlyph *ids, uint8_t count)
{
    uint16_t width = CN_RunWidth(count, 1);
    uint16_t x = (uint16_t)((LCD_WIDTH - width) / 2U);
    uint16_t y = (uint16_t)((HEADER_H - CN_GLYPH_H) / 2U);

    LCD_FillRect(0, 0, LCD_WIDTH, HEADER_H, COL_HEADER);
    CN_DrawRun(x, y, ids, count, COL_TITLE, COL_HEADER, 1);
}

/**
  * @brief  Value line with one decimal place, used for both readings.
  */
static void DrawDecimalValue(uint16_t x, uint16_t y, int32_t integer_part,
                             const char *unit, uint16_t fg)
{
    char     buffer[20];
    char    *cursor = buffer;

    StrAppendInt(&cursor, integer_part);
    StrAppend(&cursor, ".0 ");
    StrAppend(&cursor, unit);

    LCD_DrawString(x, y, buffer, fg, COL_BODY, 2);
}

/**
  * @brief  Monitor page: temperature, humidity and the ABOUT button.
  */
static void DrawMonitorValues(uint8_t dht_status, int8_t temp, uint8_t humi);

static void DrawMonitorPage(uint8_t dht_status, int8_t temp, uint8_t humi)
{
    char  buffer[24];
    char *cursor = buffer;

    LCD_FillScreen(COL_BODY);
    DrawCjkHeader(s_title_monitor, 5);

    DrawCjkLabel(24, 84, s_label_temp, 2);
    DrawCjkLabel(24, 148, s_label_humi, 2);

    DrawMonitorValues(dht_status, temp, humi);

    DrawCjkButton(64, BTN_Y, 112, BTN_H, s_caption_about, 2);

    /* panel identification, useful when the frame is not what you expect */
    cursor = buffer;
    StrAppend(&cursor, "LCD 0X");
    {
        uint8_t shift;
        uint8_t nibble;

        for (shift = 0; shift < 4U; shift++)
        {
            nibble = (uint8_t)((s_lcd_id >> ((3U - shift) * 4U)) & 0x0FU);
            *cursor = (char)((nibble < 10U) ? ('0' + nibble) : ('A' + (nibble - 10U)));
            cursor++;
        }
    }
    *cursor = '\0';

    LCD_DrawString(4, 306, buffer, COL_VALUE, COL_BODY, 1);
}

/**
  * @brief  Repaint only the two reading fields, so the periodic refresh of the
  *         monitor page does not flash the whole panel. The clear boxes are
  *         wider than the longest value ("-10.0 C" / "100.0 %RH").
  */
static void DrawMonitorValues(uint8_t dht_status, int8_t temp, uint8_t humi)
{
    char  buffer[16];
    char *cursor = buffer;

    LCD_FillRect(VAL_X, VAL_TEMP_Y - 3, VAL_W, 20, COL_BODY);
    if (dht_status == 0U)
    {
        DrawDecimalValue(VAL_X + 4, VAL_TEMP_Y, (int32_t)temp, "C", COL_VALUE);
    }
    else
    {
        LCD_DrawString(VAL_X + 4, VAL_TEMP_Y + 1, "ERR", COL_LABEL, COL_BODY, 2);
    }

    LCD_FillRect(VAL_X, VAL_HUMI_Y - 3, VAL_W, 20, COL_BODY);
    if (dht_status == 0U)
    {
        DrawDecimalValue(VAL_X + 4, VAL_HUMI_Y, (int32_t)humi, "%RH", COL_VALUE);
    }
    else
    {
        StrAppend(&cursor, "ERR ");
        StrAppendInt(&cursor, (int32_t)dht_status);
        LCD_DrawString(VAL_X + 4, VAL_HUMI_Y + 1, buffer, COL_LABEL, COL_BODY, 2);
    }
}

/**
  * @brief  About page: name, class and student number, plus the BACK button.
  */
static void DrawAboutPage(void)
{
    LCD_FillScreen(COL_BODY);
    DrawHeader("About", 2);

    /* name */
    DrawCjkLabel(24, 96, s_label_name, 2);
    CN_DrawRun(110, 96, s_name_glyphs, 3, COL_VALUE, COL_BODY, 1);

    /* class: the "24" prefix stays ASCII, the rest is Chinese */
    DrawCjkLabel(24, 146, s_label_class, 2);
    LCD_DrawString(110, 148, "24", COL_VALUE, COL_BODY, 2);
    CN_DrawRun(134, 146, s_class_glyphs, 6, COL_VALUE, COL_BODY, 1);

    /* student number */
    DrawCjkLabel(24, 196, s_label_id, 2);
    LCD_DrawString(92, 195, STUDENT_ID_TEXT, COL_VALUE, COL_BODY, 2);

    DrawButton(76, BTN_Y, 88, 34, "Back", 2);
}

/**
  * @brief  Redraw the active page.
  */
static void RedrawPage(uint8_t dht_status, int8_t temp, uint8_t humi)
{
    if (s_page == PAGE_MONITOR)
    {
        DrawMonitorPage(dht_status, temp, humi);
    }
    else
    {
        DrawAboutPage();
    }
}

/* ------------------------------- calibration ----------------------------- */
/**
  * @brief  Draw a cross marker.
  */
static void DrawCross(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_DrawHLine((uint16_t)(x - 9U), y, 19, color);
    LCD_DrawVLine(x, (uint16_t)(y - 9U), 19, color);
    LCD_DrawRect((uint16_t)(x - 3U), (uint16_t)(y - 3U), 7, 7, color);
}

/**
  * @brief  Wait for a touch and average eight samples.
  * @retval 1 = captured, 0 = timeout
  */
static uint8_t WaitForPen(uint32_t timeout_ms, uint16_t *raw_x, uint16_t *raw_y)
{
    uint32_t start = GetTick();
    uint32_t sum_x = 0;
    uint32_t sum_y = 0;
    uint32_t release;
    uint16_t x = 0;
    uint16_t y = 0;
    uint8_t  i;

    while (TP_IsPressed() == 0U)
    {
        if ((GetTick() - start) > timeout_ms)
        {
            return 0U;
        }
    }

    Delay_ms(35);

    for (i = 0; i < 8U; i++)
    {
        if (TP_GetRaw(&x, &y) != 0U)
        {
            sum_x += x;
            sum_y += y;
        }
        Delay_ms(2);
    }

    *raw_x = (uint16_t)(sum_x / 8U);
    *raw_y = (uint16_t)(sum_y / 8U);

    release = GetTick();
    while (TP_IsPressed() != 0U)
    {
        if ((GetTick() - release) > 3000U)
        {
            break;
        }
    }

    Delay_ms(30);

    return 1U;
}

/**
  * @brief  Four point calibration. Skipped when the first cross is ignored.
  */
static void RunCalibration(void)
{
    uint16_t tl_x = 0, tl_y = 0;
    uint16_t tr_x = 0, tr_y = 0;
    uint16_t bl_x = 0, bl_y = 0;
    uint16_t br_x = 0, br_y = 0;
    uint16_t left   = 20;
    uint16_t right  = (uint16_t)(LCD_WIDTH - 20U);
    uint16_t top    = 64;
    uint16_t bottom = (uint16_t)(LCD_HEIGHT - 20U);

    LCD_FillScreen(COL_BODY);
    LCD_DrawString(6, 8, "TOUCH CALIBRATION", COL_TITLE, COL_BODY, 2);
    LCD_DrawString(6, 34, "TOUCH THE CROSSES IN ORDER", COL_LABEL, COL_BODY, 1);
    LCD_DrawString(6, 270, "NO TOUCH IN 6 S = SKIP", COL_VALUE, COL_BODY, 1);

    DrawCross(left, top, COL_LABEL);
    if (WaitForPen(6000U, &tl_x, &tl_y) == 0U)
    {
        return;
    }
    DrawCross(left, top, COL_VALUE);

    DrawCross(right, top, COL_LABEL);
    if (WaitForPen(6000U, &tr_x, &tr_y) == 0U)
    {
        return;
    }
    DrawCross(right, top, COL_VALUE);

    DrawCross(left, bottom, COL_LABEL);
    if (WaitForPen(6000U, &bl_x, &bl_y) == 0U)
    {
        return;
    }
    DrawCross(left, bottom, COL_VALUE);

    DrawCross(right, bottom, COL_LABEL);
    if (WaitForPen(6000U, &br_x, &br_y) == 0U)
    {
        return;
    }
    DrawCross(right, bottom, COL_VALUE);

    s_calib.x_min = ((int32_t)tl_x + (int32_t)bl_x) / 2;
    s_calib.x_max = ((int32_t)tr_x + (int32_t)br_x) / 2;
    s_calib.y_min = ((int32_t)tl_y + (int32_t)tr_y) / 2;
    s_calib.y_max = ((int32_t)bl_y + (int32_t)br_y) / 2;

    if ((s_calib.x_max == s_calib.x_min) || (s_calib.y_max == s_calib.y_min))
    {
        s_calib.x_min = 250;
        s_calib.x_max = 3750;
        s_calib.y_min = 250;
        s_calib.y_max = 3750;
    }
}

/**
  * @brief  Map raw values to panel pixels.
  */
static void MapToPixel(uint16_t raw_x, uint16_t raw_y, uint16_t *px, uint16_t *py)
{
    int32_t span_x = s_calib.x_max - s_calib.x_min;
    int32_t span_y = s_calib.y_max - s_calib.y_min;
    int32_t x;
    int32_t y;

    if ((span_x == 0) || (span_y == 0))
    {
        *px = (uint16_t)(LCD_WIDTH / 2U);
        *py = (uint16_t)(LCD_HEIGHT / 2U);
        return;
    }

    x = ((int32_t)raw_x - s_calib.x_min) * (int32_t)(LCD_WIDTH - 1);
    x = x / span_x;

    y = ((int32_t)raw_y - s_calib.y_min) * (int32_t)(LCD_HEIGHT - 1);
    y = y / span_y;

    if (x < 0)
    {
        x = 0;
    }
    if (x > (int32_t)(LCD_WIDTH - 1))
    {
        x = (int32_t)(LCD_WIDTH - 1);
    }
    if (y < 0)
    {
        y = 0;
    }
    if (y > (int32_t)(LCD_HEIGHT - 1))
    {
        y = (int32_t)(LCD_HEIGHT - 1);
    }

    *px = (uint16_t)x;
    *py = (uint16_t)y;
}

/**
  * @brief  Check whether a point falls inside a rectangle.
  */
static uint8_t InRect(uint16_t px, uint16_t py, uint16_t x, uint16_t y,
                      uint16_t w, uint16_t h)
{
    if ((px < x) || (py < y))
    {
        return 0U;
    }
    if ((px >= (uint16_t)(x + w)) || (py >= (uint16_t)(y + h)))
    {
        return 0U;
    }

    return 1U;
}

/**
  * @brief  Run one conversion and remember the last result.
  */
static uint8_t s_dht_status = 1U;
static int8_t  s_temp = 0;
static uint8_t s_humi = 0;

static void RefreshSensor(void)
{
    int8_t  temp = 0;
    uint8_t humi = 0;

    s_dht_status = DHT11_Read(&temp, &humi);

    if (s_dht_status == 0U)
    {
        s_temp = temp;
        s_humi = humi;
    }
}

/**
  * @brief  Entry point.
  */
void App_Run(uint16_t lcd_id)
{
    uint16_t raw_x = 0;
    uint16_t raw_y = 0;
    uint16_t px = 0;
    uint16_t py = 0;
    uint8_t  pen_down = 0;
    uint8_t  tap_valid = 0;
    uint16_t tap_x = 0;
    uint16_t tap_y = 0;
    uint32_t last_sensor = 0;

    s_lcd_id = lcd_id;

    RunCalibration();

    RefreshSensor();
    last_sensor = GetTick();

    RedrawPage(s_dht_status, s_temp, s_humi);

    while (1)
    {
        /* ---- touch ---- */
        if (TP_GetRaw(&raw_x, &raw_y) != 0U)
        {
            MapToPixel(raw_x, raw_y, &px, &py);

            if (pen_down == 0U)
            {
                tap_valid = 1U;
                tap_x = px;
                tap_y = py;
            }

            pen_down = 1U;
        }
        else
        {
            if ((pen_down != 0U) && (tap_valid != 0U))
            {
                if (s_page == PAGE_MONITOR)
                {
                    if (InRect(tap_x, tap_y, 64, BTN_Y, 112, BTN_H) != 0U)
                    {
                        s_page = PAGE_ABOUT;
                        RedrawPage(s_dht_status, s_temp, s_humi);
                    }
                }
                else
                {
                    if (InRect(tap_x, tap_y, 76, BTN_Y, 88, 34U) != 0U)
                    {
                        s_page = PAGE_MONITOR;
                        RefreshSensor();
                        last_sensor = GetTick();
                        RedrawPage(s_dht_status, s_temp, s_humi);
                    }
                }
            }

            pen_down = 0U;
            tap_valid = 0U;
        }

        /* ---- sensor, once every two seconds, monitor page only ---- */
        if ((s_page == PAGE_MONITOR) && ((GetTick() - last_sensor) >= 2000U))
        {
            last_sensor = GetTick();
            RefreshSensor();
            /* repaint the readings only: a full page clear every 2 s flickers */
            DrawMonitorValues(s_dht_status, s_temp, s_humi);
        }
    }
}
