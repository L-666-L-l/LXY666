/**
  ******************************************************************************
  * @file    app_pedometer.c
  * @brief   Step counting and the pedometer UI.
  *
  *          Counting method (integer only, no floating point, no sqrt):
  *            1. sample the accelerometer at 50 Hz;
  *            2. each axis keeps a slow baseline (a 1/64 low pass, about 1.3 s
  *               at 50 Hz) which follows gravity and body tilt;
  *            3. the dynamic part d = sample - baseline is squared and summed,
  *               so mag2 = |d|^2, expressed with 4096 units per g;
  *            4. a step is counted when mag2 climbs over 0.20 g while the
  *               detector is armed, after at least 260 ms since the previous
  *               step, and the detector only re-arms once mag2 falls back
  *               under 0.08 g.  That hysteresis is what stops one foot strike
  *               from being counted twice, and the 260 ms floor rejects the
  *               100 steps/min ceiling of a fast walk (166 ms per step would
  *               be running).
  *
  *          Distance and calories are estimates: 0.65 m per step, and
  *          0.04 kcal per step for a 60 kg walker.
  ******************************************************************************
  */
#include "app_pedometer.h"
#include "bsp_delay.h"
#include "bsp_ili9341_lcd.h"
#include "bsp_lcd_font.h"
#include "bsp_lcd_cn_font.h"
#include "bsp_xpt2046.h"
#include "bsp_mpu6050.h"

/* ------------------------------- palette ----------------------------------- */
#define COL_HEADER      0xC4D4   /* dusty mauve, same as the LCD project     */
#define COL_BODY        0xDF9E   /* pale blue grey                           */
#define COL_TITLE       0x0000
#define COL_LABEL       0xF800   /* red row labels                           */
#define COL_VALUE       0x0010   /* deep navy readings                       */
#define COL_BAR_BG      0x8410
#define COL_BAR_FG      0x07E0
#define COL_BUTTON_FG   0x0000
#define COL_BUTTON_BG   0xFFFF

/* ------------------------------ geometry ----------------------------------- */
#define HEADER_H        46
#define BTN_H           40
#define BTN_Y           246

#define NUM_Y           78
#define ROW1_Y          124
#define ROW2_Y          160
#define BAR_LABEL_Y     194
#define BAR_X           76
#define BAR_Y           196
#define BAR_W           140
#define BAR_H           10

/* ------------------------------ algorithm ---------------------------------- */
#define SAMPLE_MS       20U      /* 50 Hz                                    */
#define WARMUP_SAMPLES  40U      /* 0.8 s of baseline seeding, no counting   */
#define STEP_MIN_MS     260U     /* refractory, 230 steps/min ceiling        */
#define ACC_PER_G       4096L    /* raw value / 4 -> 4096 per g              */

/* 0.20 g and 0.08 g, squared, in (raw/4)^2 units */
#define THR_HIGH2       670000L
#define THR_LOW2        107000L

#define STEP_LEN_CM     65U      /* 0.65 m per step                          */
#define STEPS_MAX       99999UL

/* ------------------------------ page state --------------------------------- */
static uint16_t s_lcd_id = 0;

static int32_t  s_bx = 0;
static int32_t  s_by = 0;
static int32_t  s_bz = 0;
static uint32_t s_samples = 0;
static uint32_t s_steps = 0;
static uint32_t s_last_step = 0;
static int32_t  s_peak2 = 0;
static uint8_t  s_armed = 0;

/* ---------------------------- string helpers ------------------------------- */
static char *StrAppend(char *p, const char *s)
{
    while (*s != '\0')
    {
        *p = *s;
        p++;
        s++;
    }

    return p;
}

static char *StrAppendUInt(char *p, uint32_t value, uint8_t min_digits)
{
    char     tmp[12];
    uint8_t  n = 0;
    uint32_t v = value;

    do
    {
        tmp[n] = (char)('0' + (v % 10UL));
        v /= 10UL;
        n++;
    } while ((v != 0UL) && (n < 12U));

    while (n < min_digits)
    {
        tmp[n] = '0';
        n++;
    }

    /* the digits came out reversed */
    while (n > 0U)
    {
        n--;
        *p = tmp[n];
        p++;
    }

    return p;
}

/* --------------------------- drawing primitives ---------------------------- */
static void DrawCjkHeader(const CnGlyph *ids, uint8_t count)
{
    uint16_t w = CN_RunWidth(count, 1U);

    LCD_FillRect(0, 0, LCD_WIDTH, HEADER_H, COL_HEADER);
    CN_DrawRun((uint16_t)((LCD_WIDTH - w) / 2U), (uint16_t)((HEADER_H - CN_GLYPH_H) / 2U),
               ids, count, COL_TITLE, COL_HEADER, 1U);
}

static void DrawCjkLabel(uint16_t x, uint16_t y, const CnGlyph *ids, uint8_t count)
{
    uint16_t w = CN_DrawRun(x, y, ids, count, COL_LABEL, COL_BODY, 1U);

    /* a colon two pixels behind the label, centred on the 16 px glyph box:
       the ASCII cell is 7 px tall, so it starts 5 px below the glyph top */
    LCD_DrawString((uint16_t)(x + w + 2U), (uint16_t)(y + 5U), ":",
                   COL_LABEL, COL_BODY, 1U);
}

static void DrawCjkButton(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          const CnGlyph *ids, uint8_t count)
{
    uint16_t tw = CN_RunWidth(count, 2U);

    LCD_FillRect(x, y, w, h, COL_BUTTON_BG);
    LCD_DrawRect(x, y, w, h, COL_TITLE);
    CN_DrawRun((uint16_t)(x + (uint16_t)((w - tw) / 2U)),
               (uint16_t)(y + (uint16_t)((h - (CN_GLYPH_H * 2U)) / 2U)),
               ids, count, COL_BUTTON_FG, COL_BUTTON_BG, 2U);
}

/**
  * @brief  Five digit step counter, scale 4, always padded with zeros.
  */
static void DrawStepNumber(uint32_t steps)
{
    char    buffer[8];
    char   *cursor = buffer;

    cursor = StrAppendUInt(cursor, steps, 5U);
    *cursor = '\0';

    LCD_FillRect(52, NUM_Y - 2, 136, 32, COL_BODY);
    LCD_DrawString(60, NUM_Y, buffer, COL_VALUE, COL_BODY, 4);
}

/**
  * @brief  Distance in km with two decimals, calories with one.
  */
static void DrawDerived(uint32_t steps)
{
    char     buffer[20];
    char    *cursor;
    uint32_t cm;
    uint32_t kcal_tenths;

    cm = steps * STEP_LEN_CM;

    cursor = buffer;
    cursor = StrAppendUInt(cursor, cm / 100000UL, 1U);
    cursor = StrAppend(cursor, ".");
    cursor = StrAppendUInt(cursor, (cm % 100000UL) / 1000UL, 2U);
    cursor = StrAppend(cursor, " KM");
    *cursor = '\0';

    LCD_FillRect(92, ROW1_Y - 2, 144, 20, COL_BODY);
    LCD_DrawString(96, ROW1_Y, buffer, COL_VALUE, COL_BODY, 2);

    kcal_tenths = (steps * 2UL) / 5UL;

    cursor = buffer;
    cursor = StrAppendUInt(cursor, kcal_tenths / 10UL, 1U);
    cursor = StrAppend(cursor, ".");
    cursor = StrAppendUInt(cursor, kcal_tenths % 10UL, 1U);
    cursor = StrAppend(cursor, " KCAL");
    *cursor = '\0';

    LCD_FillRect(92, ROW2_Y - 2, 144, 20, COL_BODY);
    LCD_DrawString(96, ROW2_Y, buffer, COL_VALUE, COL_BODY, 2);
}

/**
  * @brief  Activity bar, driven by the decaying peak of |d|^2.
  *         Full scale is 0.60 g, that is 2458^2 = 6 040 000.
  */
static void DrawActivityBar(int32_t peak2)
{
    uint16_t fill = 0U;

    if (peak2 > 0)
    {
        int32_t px = peak2 / 30000L;

        if (px > (int32_t)BAR_W)
        {
            px = (int32_t)BAR_W;
        }
        fill = (uint16_t)px;
    }

    LCD_FillRect(BAR_X, BAR_Y, BAR_W, BAR_H, COL_BAR_BG);
    if (fill > 0U)
    {
        LCD_FillRect(BAR_X, BAR_Y, fill, BAR_H, COL_BAR_FG);
    }
}

static void DrawMonitorPage(uint32_t steps, int32_t peak2)
{
    static const CnGlyph title[3]   = { CN_JI, CN_BU, CN_QI };
    static const CnGlyph dist_lbl[2] = { CN_JU, CN_LI2 };
    static const CnGlyph kcal_lbl[3] = { CN_KA, CN_LU, CN_LI3 };
    static const CnGlyph reset_lbl[2] = { CN_QING, CN_LING };
    char  buffer[16];
    char *cursor = buffer;

    LCD_FillScreen(COL_BODY);
    DrawCjkHeader(title, 3U);

    DrawStepNumber(steps);

    DrawCjkLabel(20, ROW1_Y, dist_lbl, 2U);
    DrawCjkLabel(20, ROW2_Y, kcal_lbl, 3U);
    DrawDerived(steps);

    LCD_DrawString(20, BAR_LABEL_Y, "LEVEL", COL_LABEL, COL_BODY, 1);
    DrawActivityBar(peak2);

    DrawCjkButton(64, BTN_Y, 112, BTN_H, reset_lbl, 2U);

    /* sensor identification, useful when the frame is not what you expect */
    cursor = StrAppend(buffer, "MPU6050 0X68  LCD 0X");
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

/* ------------------------------ step engine -------------------------------- */
/**
  * @brief  Feed one sample, return 1 when a step was just counted.
  */
static uint8_t PedoProcess(int16_t ax, int16_t ay, int16_t az)
{
    int32_t  dx;
    int32_t  dy;
    int32_t  dz;
    int32_t  mag2;
    uint32_t now = GetTick();
    uint8_t  counted = 0U;

    if (s_samples < WARMUP_SAMPLES)
    {
        /* fast baseline lock, no counting before the filter has settled */
        if (s_samples == 0U)
        {
            s_bx = ax;
            s_by = ay;
            s_bz = az;
        }
        else
        {
            s_bx += (int32_t)(ax - s_bx) / 8;
            s_by += (int32_t)(ay - s_by) / 8;
            s_bz += (int32_t)(az - s_bz) / 8;
        }
        s_samples++;
        s_peak2 = 0;
        s_armed = 0U;
        return 0U;
    }

    dx = (int32_t)(ax - s_bx) / 4;
    dy = (int32_t)(ay - s_by) / 4;
    dz = (int32_t)(az - s_bz) / 4;

    mag2 = (dx * dx) + (dy * dy) + (dz * dz);

    /* peak hold with a 5 % decay per sample, drives the activity bar */
    if (mag2 > s_peak2)
    {
        s_peak2 = mag2;
    }
    else
    {
        s_peak2 -= s_peak2 / 32;
    }

    if (mag2 < THR_LOW2)
    {
        s_armed = 1U;
    }

    if ((s_armed != 0U) && (mag2 > THR_HIGH2) &&
        ((now - s_last_step) >= STEP_MIN_MS))
    {
        s_last_step = now;
        s_armed = 0U;
        counted = 1U;

        if (s_steps < STEPS_MAX)
        {
            s_steps++;
        }
    }

    /* slow baseline, 1/64 per sample */
    s_bx += (int32_t)(ax - s_bx) / 64;
    s_by += (int32_t)(ay - s_by) / 64;
    s_bz += (int32_t)(az - s_bz) / 64;

    return counted;
}

/* ------------------------------ touch support ------------------------------ */
typedef struct
{
    int32_t x_min;
    int32_t x_max;
    int32_t y_min;
    int32_t y_max;
} TouchCalib_t;

static TouchCalib_t s_calib = { 250, 3750, 250, 3750 };

static void DrawCross(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_DrawHLine((uint16_t)(x - 6U), y, 13U, color);
    LCD_DrawVLine(x, (uint16_t)(y - 6U), 13U, color);
    LCD_DrawRect((uint16_t)(x - 8U), (uint16_t)(y - 8U), 17U, 17U, color);
}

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

/* --------------------------- sensor start up ------------------------------- */
/**
  * @brief  Block until the MPU6050 answers, showing the failing status.
  */
static void WaitForSensor(void)
{
    uint8_t status = MPU6050_Init();

    while (status != MPU_OK)
    {
        LCD_FillScreen(COL_BODY);
        LCD_DrawString(10, 90, "MPU6050 NOT FOUND", COL_LABEL, COL_BODY, 2);
        LCD_DrawString(10, 130, "SCL -> PB6  (JP5 pin 1)", COL_VALUE, COL_BODY, 1);
        LCD_DrawString(10, 150, "SDA -> PB7  (JP5 pin 2)", COL_VALUE, COL_BODY, 1);
        LCD_DrawString(10, 170, "VCC -> 3V3, GND -> GND", COL_VALUE, COL_BODY, 1);

        if (status == MPU_ERR_NO_DEVICE)
        {
            LCD_DrawString(10, 210, "ERR 1  NO ACK ON BUS", COL_LABEL, COL_BODY, 1);
        }
        else
        {
            LCD_DrawString(10, 210, "ERR 2  WHO_AM_I != 0X68", COL_LABEL, COL_BODY, 1);
        }

        LCD_DrawString(10, 240, "RETRYING EVERY SECOND", COL_VALUE, COL_BODY, 1);

        Delay_ms(1000);
        status = MPU6050_Init();
    }
}

/* -------------------------------- entry point ------------------------------ */
void App_Pedometer(uint16_t lcd_id)
{
    uint16_t raw_x = 0;
    uint16_t raw_y = 0;
    uint16_t px = 0;
    uint16_t py = 0;
    uint8_t  pen_down = 0;
    uint8_t  tap_valid = 0;
    uint16_t tap_x = 0;
    uint16_t tap_y = 0;
    int16_t  ax = 0;
    int16_t  ay = 0;
    int16_t  az = 0;
    uint32_t last_sample;
    uint32_t last_draw;
    uint32_t shown_steps = 0xFFFFFFFFUL;
    int32_t  shown_peak = -1;

    s_lcd_id = lcd_id;

    RunCalibration();
    WaitForSensor();

    /* let the baseline settle before the first frame is painted */
    last_sample = GetTick();
    while (s_samples < WARMUP_SAMPLES)
    {
        if ((GetTick() - last_sample) >= SAMPLE_MS)
        {
            last_sample = GetTick();
            if (MPU6050_ReadAccelRaw(&ax, &ay, &az) == 0U)
            {
                (void)PedoProcess(ax, ay, az);
            }
        }
    }

    DrawMonitorPage(s_steps, s_peak2);
    shown_steps = s_steps;
    shown_peak = s_peak2;
    last_draw = GetTick();
    last_sample = GetTick();

    while (1)
    {
        /* ---- sample at 50 Hz ---- */
        if ((GetTick() - last_sample) >= SAMPLE_MS)
        {
            last_sample = GetTick();

            if (MPU6050_ReadAccelRaw(&ax, &ay, &az) == 0U)
            {
                (void)PedoProcess(ax, ay, az);
            }
        }

        /* ---- touch, level polled ---- */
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
                if (InRect(tap_x, tap_y, 64, BTN_Y, 112, BTN_H) != 0U)
                {
                    s_steps = 0;
                    s_peak2 = 0;
                    s_last_step = GetTick();
                    DrawStepNumber(s_steps);
                    DrawDerived(s_steps);
                    shown_steps = s_steps;
                    shown_peak = s_peak2;
                }
            }

            pen_down = 0U;
            tap_valid = 0U;
        }

        /* ---- repaint only what changed, five times a second ---- */
        if ((GetTick() - last_draw) >= 200U)
        {
            last_draw = GetTick();

            if (s_steps != shown_steps)
            {
                DrawStepNumber(s_steps);
                DrawDerived(s_steps);
                shown_steps = s_steps;
            }

            if ((s_peak2 - shown_peak) > 30000L || (shown_peak - s_peak2) > 30000L)
            {
                DrawActivityBar(s_peak2);
                shown_peak = s_peak2;
            }
        }
    }
}
