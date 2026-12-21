# LCD_ILI9341_Touch

Two page interface for the Fire "Zhinanzhe" board (STM32F103ZET6):
a live DHT11 temperature and humidity page, and an "About" page with the
student information. The panel is an ILI9341 3.2" TFT on the FSMC 16-bit 8080
bus, the touch panel is an XPT2046 on bit-banged GPIO.

Pins come from the board schematic (`野火_指南者原理图`, page 5, connector JP8
`WF3.2LCD`), not from copied example code.

## What the two pages look like

`preview.png` is a rendering of the exact layout coordinates used by
`app_ui.c`; it is a mock-up, not a photo of the panel.

**Page 1, monitor**

| Element | Content |
|---|---|
| header strip | `温湿度监测` |
| line 1 | `温度:` then `26.0 C`, refreshed every 2 s |
| line 2 | `湿度:` then `60.0 %RH` |
| button | `关于` opens page 2 |
| footer | `LCD 0X9341`, the panel ID read over the bus |

**Page 2, about** (same arrangement as the reference photo)

| Element | Content |
|---|---|
| header strip | `About` |
| line 1 | `姓名：` `刘行宇` |
| line 2 | `班级：` `24应用物理一班` |
| line 3 | `学号：` `249051191027` |
| button | `Back` returns to page 1 |

## Wiring

| Signal | Pin | Note |
|---|---|---|
| DB00..DB15 | PD14, PD15, PD0, PD1, PE7..PE15, PD8, PD9, PD10 | FSMC_D0..D15 |
| LCD_CS | PD7 | FSMC_NE1, bank1 base `0x60000000` |
| LCD_RD | PD4 | FSMC_NOE |
| LCD_WR | PD5 | FSMC_NWE |
| LCD_RS | PD11 | FSMC_A16, data port at `+0x20000` |
| LCD_RST | PE1 | GPIO output |
| LCD_BL | PD12 | **active low**, low = backlight on |
| DCLK | PE0 | XPT2046 clock, software SPI |
| DIN | PE2 | XPT2046 MOSI |
| DOUT | PE3 | XPT2046 MISO |
| TP_CS | PD13 | XPT2046 chip select |
| PENIRQ | PE4 | low = touched, polled as a level |
| DHT11 DATA | PB9 | 3.3 V, GND, one data line with pull-up |

## Build

1. Open `Project\LCD_ILI9341_Touch.uvprojx`, Keil MDK 5, ARMCC V5.05.
2. `F7` builds, `F8` downloads, the hex lands in `Output\`.

Verified on this machine: `Code=6998 RO-data=1430 RW-data=52 ZI-data=1028`,
`0 Error(s), 0 Warning(s)`.

## Files

| File | Purpose |
|---|---|
| `main.c` | start order: time base, LCD, backlight, touch, DHT11, panel ID |
| `bsp_delay.c/.h` | 1 ms SysTick tick and DWT cycle counter for `Delay_us` |
| `bsp_ili9341_lcd.c/.h` | FSMC setup, reset, register table, drawing primitives |
| `bsp_lcd_font.c/.h` | 5x7 ASCII font and the string renderer |
| `bsp_lcd_cn_font.c/.h` | 16x16 Chinese glyphs, 21 characters, enum addressed |
| `bsp_xpt2046.c/.h` | software SPI, 12 bit conversions, 5 sample median |
| `bsp_dht11.c/.h` | single wire sensor, blocking read of about 21 ms |
| `app_ui.c/.h` | the two pages, button hit boxes, 4 point touch calibration |

## Why the Chinese glyphs are stored as an enum

The source files are UTF-8 while Keil AC5 reads them in the local code page, so
a Chinese literal inside a `.c` file would arrive as mojibake. Instead each
needed character is rendered once from SimSun at 16 px, stored as 16 rows of
16 bits, and addressed by an identifier (`CN_LIU`, `CN_HANG`, ...). The strings
are then built from those identifiers, and no Chinese byte ever travels through
the compiler. 21 glyphs cost 672 bytes of flash, a full GB2312 font would cost
about 280 KB.

## Behaviours you should know

1. **Calibration runs first.** Four crosses, 6 s timeout each. If the first
   cross is ignored the step is skipped and default limits are used, so the
   screen always reaches page 1.
2. **The sensor is read every 2 s, and only on page 1.** DHT11 requires at
   least 2 s between conversions; a faster poll returns stale or failed frames.
   Only the two reading fields are repainted on each refresh, so the page does
   not flash every 2 s.
3. **Error handling.** If the sensor does not answer, the page shows `ERR 1`
   (no response) or `ERR 2` (checksum). The last good value is kept.
4. **Touch is level polled, never interrupt driven.** Contact bounce on a
   resistive panel fires a burst of edges on PENIRQ.

## Troubleshooting

| Symptom | Check |
|---|---|
| Screen black, ID reads 0 | FSMC timing, `stm32f10x_fsmc.c` in the project |
| Screen black but ID is `0x9341` | backlight polarity on PD12 |
| Chinese shows as blocks | the glyph table order must match the enum |
| `ERR 1` on the monitor page | DHT11 data line on PB9, 3.3 V supply, pull-up |
| `ERR 2` | bit timing, something is preempting `DHT11_Read` |
| Touch draws in the wrong place | rerun calibration, or edit `s_calib` defaults |
