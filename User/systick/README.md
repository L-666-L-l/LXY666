# systick —— RGB 七种花色（SysTick 定时器版）

位置：`D:\lxy\xxx\Demo_Code\User\systick`
由 `User\LED_Modular` 演化而来，**新建的一套自包含文件**，`LED_Modular`、`zhongduan`、`chuankou`、`lll`、`BEEP_SOS` 里的文件一个都没有改动。

## 功能

- 花色循环：`红 → 绿 → 蓝 → 红绿 → 红蓝 → 绿蓝 → 红绿蓝`，每种停留 500ms，一轮 3.5 秒。
- **K1（PA0）**：按一下全灭，再按一下从当前花色继续（重新计 500ms）。
- **K2（PC13）**：蜂鸣器（PA8）响 / 停；K1 关灯时蜂鸣器一并静音。
- 计时全部由 **SysTick（1ms 计数）** 提供，不用 TIM，也不用空循环延时。

## 和原版 LED_Modular 的差别

| 项目 | LED_Modular（原版） | systick（本版） |
|---|---|---|
| 时基来源 | `bsp_delay.c` 空循环 `Delay_ms()` | `bsp_tick.c` 的 SysTick 1ms |
| 换色判定 | 任务调用次数 `s_tick++` 累加到 50 | `Tick_Elapsed()` 读毫秒时基 |
| 主循环 | 每圈被 `Delay_ms(10)` 卡住 | 全速循环，10ms 判定一次 |
| 1ms 准不准 | 取决于主频和编译优化，需实测 | 硬件计数，72MHz 下固定 1ms |
| 按键响应 | 最坏要等 10ms 延时结束 | 同样 10ms 扫描，但不再堵在延时里 |

## 文件清单（13 个）

| 文件 | 作用 | 来源 |
|---|---|---|
| `main.c` | 入口：初始化 + 10ms 非阻塞调度 | 新写 |
| `app_led.c/.h` | 花色表、K1/K2 逻辑，改用 Tick_Elapsed 计时 | 改（原 app_led 基础上） |
| `bsp_tick.c/.h` | SysTick 1ms 时基 | 新增（取代 bsp_delay） |
| `bsp_led.c/.h` | PB5 红 / PB0 绿 / PB1 蓝，共阳极低电平亮 | 原样复制 |
| `bsp_key.c/.h` | 按键边沿扫描（非阻塞） | 原样复制 |
| `bsp_beep.c/.h` | PA8，PNP 三极管，低电平响 | 原样复制 |
| `README.md` | 本文 | — |

本版没有 `bsp_delay.c/h`，也不需要它。

## SysTick 是怎么用的

```c
SysTick->LOAD = SystemCoreClock / 1000 - 1;   /* 72MHz → 71999，即 1ms */
SysTick->VAL  = 0;
SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
```

默认是**查询方式**：不开 SysTick 中断，主循环调用 `Tick_Service()` 检测 `COUNTFLAG`，每到一次就 `s_ms++`。
好处是 `User\stm32f10x_it.c` 里那个空的 `SysTick_Handler` 不用动——`bsp_tick.c` 里不定义同名函数，就不会出现 `multiply defined`。

想改成**中断方式**：把 `bsp_tick.h` 里的 `TICK_USE_INTERRUPT` 改成 1，同时把 `User\stm32f10x_it.c` 里的 `SysTick_Handler` 整段注释掉，再把 `bsp_tick.c` 里被 `#if` 屏蔽的那份打开（改宏后自动生效）。两种方式对外接口完全一样，`main.c` 和 `app_led.c` 都不用改。

## 接进 Keil 工程

1. USER 组里加这 6 个 `.c`：`..\..\User\systick\main.c`、`app_led.c`、`bsp_tick.c`、`bsp_led.c`、`bsp_key.c`、`bsp_beep.c`。
2. Options → C/C++ → Include Paths 加 `..\..\User\systick`，否则报 `cannot open source input file "app_led.h"`。
3. FWlib 组不需要补文件：SysTick 属于 CMSIS 内核，`stm32f10x_gpio.c` 原工程已有。
4. **一次只挂一套**：别把 `LED_Modular\app_led.c` 和 `systick\app_led.c` 同时加进工程，会重复定义且有两个 `main()`。

## 调参位置

- 换色快慢：`app_led.h` 里的 `APP_STEP_MS`（500 = 0.5 秒一种）。
- 按键扫描周期：`app_led.h` 里的 `APP_TASK_PERIOD_MS`（10ms，别大于 20，否则消抖变差）。
- 花色顺序：`app_led.c` 里的 `s_pattern[]`，改表即可，`PATTERN_NUM` 自动跟着变。

## 上手检查

- 下载后红灯亮，之后每 0.5 秒按顺序换色，3.5 秒一轮。
- 按 K1 三色全灭、蜂鸣器同时停；再按回到原花色继续。
- 按 K2 蜂鸣器响 / 停，灯照常换色。
- 觉得换色节奏和秒表对不上，说明系统主频不是 72MHz，检查 `system_stm32f10x.c` 里的 `SYSCLK_FREQ_72MHz` 是否定义。
