# MPU6050_Pedometer

A step counter on the Fire "Zhinanzhe" board (STM32F103ZET6) with the 3.2 inch
ILI9341 panel. Steps are counted from the MPU6050 accelerometer, shown on screen
with distance and calories, and cleared with an on screen button.

```
Code=7938  RO-data=1062  RW-data=80  ZI-data=1024      0 Error(s) 0 Warning(s)
```

## Wiring

The board has no on board IMU. The module goes on header **JP5**, the 6x2
header marked `I2C1/2-USART2/3`:

| Module pin | Board pin | Note |
|---|---|---|
| VCC | 3V3 | 3V3 preferred, so SDA never exceeds the 3V3 logic level |
| GND | GND | |
| SCL | PB6 | JP5 pin 1, shared with the AT24C02 on the same bus |
| SDA | PB7 | JP5 pin 2, 4k7 pull-up already fitted on the board |
| INT | not connected | the driver polls, no interrupt line needed |

The MPU6050 answers at address `0x68` (AD0 tied low on every common breakout),
so it does not collide with the EEPROM at `0x50` even though they share PB6/PB7.

## Screen

```
+------------------------------------------+
|              计步器                       |   mauve header, 46 px
+------------------------------------------+
|              00642                       |   five digits, 5x7 font at scale 4
|                                          |
|  距离:      0.65 KM                      |   red label, navy value
|  卡路里:    25.7 KCAL                    |
|  LEVEL [============        ]            |   activity bar, 0.60 g full scale
|                                          |
|        +----------------+                |
|        |      清零      |                |   reset button, tap to clear
|        +----------------+                |
|  MPU6050 0X68  LCD 0X9341                |   panel identification
+------------------------------------------+
```

Refresh is incremental: the digits and the two readings are only repainted when
the count changes, and the bar only when its width moves by at least one pixel,
so the page does not flash at 5 Hz.

## Counting method

No floating point and no `sqrt`: the M3 core has no FPU, and squaring keeps
everything in `int32`.

1. Sample the accelerometer every 20 ms (50 Hz), six bytes in one burst read.
2. Each axis keeps a slow baseline, `base += (sample - base) / 64`, roughly a
   1.3 s low pass, which absorbs gravity and the tilt of the board.
3. The dynamic part is `d = sample - base`, scaled to 4096 units per g
   (`raw / 4`, since the raw scale is 16384 LSB/g at +-2 g).
4. `mag2 = dx*dx + dy*dy + dz*dz` is compared against two thresholds:
   - **0.20 g** raises the step: `THR_HIGH2 = 670000`
   - **0.08 g** re-arms the detector: `THR_LOW2 = 107000`
5. A step is counted only when the detector is armed, `mag2` is above the high
   threshold, and at least **260 ms** has passed since the previous step. The
   re-arm condition is what stops a single foot strike being counted twice;
   the 260 ms floor caps the counter at 230 steps/min, above the fastest walk.
6. The first 40 samples (0.8 s) only seed the baseline, nothing is counted.

Distance and calories are estimates, not measurements:

```
distance = steps * 0.65 m
calories = steps * 0.04 kcal        (a 60 kg walker)
```

Both constants sit at the top of `app_pedometer.c` if you want to change the
stride length or the body mass assumption.

## Files

| File | Purpose |
|---|---|
| `main.c` | clock, LCD, touch, panel ID, hand over to the app |
| `app_pedometer.c/.h` | counting state machine, UI, calibration, reset |
| `bsp_i2c_soft.c/.h` | bit-banged I2C master on PB6/PB7, about 150 kHz |
| `bsp_mpu6050.c/.h` | wake up, WHO_AM_I check, 50 Hz accel burst read |
| `bsp_ili9341_lcd.c/.h` | FSMC 8080 panel driver, command `0x60000000` |
| `bsp_lcd_font.c/.h` | 5x7 ASCII font |
| `bsp_lcd_cn_font.c/.h` | 10 glyph 16x16 Chinese table for this UI only |
| `bsp_xpt2046.c/.h` | resistive touch, software SPI |
| `bsp_delay.c/.h` | SysTick milliseconds plus a DWT microsecond delay |

The Chinese glyphs are addressed by enum id, never by a string literal: Keil
AC5 reads `.c` files with the local code page, so a literal would be mangled on
a machine that is not set to GBK.

## Behaviour you should know

1. **Calibration runs first.** Four crosses, 6 s timeout each. If the first
   cross is ignored the step is skipped and the default limits are used.
2. **No sensor, no loop.** If the MPU6050 does not answer, an error page shows
   the wiring and the failure code, and the driver retries every second:
   `ERR 1` = nothing acknowledges on the bus, `ERR 2` = `WHO_AM_I` is not `0x68`.
3. **The count is not stored.** Power off loses it, this build has no EEPROM
   write. The AT24C02 on the same bus is the obvious place to keep it.
4. **Shaking the board counts steps.** The detector is a threshold on the
   acceleration magnitude; it has no idea whether a foot caused it.

## Troubleshooting

| Symptom | Check |
|---|---|
| `ERR 1` on start | SCL/SDA swapped, module unpowered, PB6/PB7 not on JP5 pins 1/2 |
| `ERR 2` | module is an MPU6500 clone reporting `0x70`, adjust `MPU_WHO_AM_I_VALUE` |
| Screen black, ID reads 0 | FSMC timing, `stm32f10x_fsmc.c` in the project |
| Steps run wild | raise `THR_HIGH2`, shorten `STEP_MIN_MS` is wrong, lengthen it |
| No steps at all | lower `THR_HIGH2` to about `400000`, walk 20 paces to test |
| Touch offset | rerun calibration, hold the stylus still, 8 samples are averaged |

## Flashing

Open `Project\MPU6050_Pedometer.uvprojx` and press F8, or flash
`Output\MPU6050_Pedometer.hex` with your own tool.
