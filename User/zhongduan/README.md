# zhongduan —— LED 花色显示（外部中断版）

位置：`D:\lxy\xxx\Demo_Code\User\zhongduan`
本文件夹是**独立一套**，自包含，不覆盖、不引用 `User` 下其他实验的任何文件。

## 功能

- PA0(K1) / PC13(K2) 走 **EXTI 外部中断**：按下即进中断，微秒级记录事件，主循环立刻执行。
- PB5/PB0/PB1 三色灯按 **红 → 绿 → 蓝 → 红绿 → 红蓝 → 绿蓝 → 红绿蓝** 循环，每 500ms 换一种（SysTick 1ms 硬件时基）。
- K1：花色显示 / 全部熄灭（关灯时蜂鸣器一并停，K2 状态记住）；K2：蜂鸣器 PA8 响 / 停。
- 消抖不再用延时，中断里看时间戳，20ms 内的重复沿丢弃，并复核一次电平挡毛刺。

## 文件清单

| 文件 | 作用 | 是否改过 |
|---|---|---|
| `main.c` | 入口，初始化 + 死循环调 `App_LedTask()` | 改（去掉 Delay_ms） |
| `app_led.c/.h` | 花色表、K1/K2 逻辑、蜂鸣器 | 改（事件驱动 + 时基） |
| `bsp_key.c/.h` | EXTI0 / EXTI15_10 中断服务函数 + 消抖 | 重写 |
| `bsp_tick.c/.h` | SysTick 1ms 时基 | 新增 |
| `bsp_led.c/.h` | PB5 红 / PB0 绿 / PB1 蓝，共阳极低电平亮 | 未改 |
| `bsp_beep.c/.h` | PA8，PNP 三极管，低电平响 | 未改 |

没有 `bsp_delay.c/h`，本版不再需要。

## 接进这个 Keil 工程（关键，别漏）

1. **USER 组**：把 `main.c` 的路径从 `..\..\User\main.c` 改成 `..\..\User\zhongduan\main.c`；再把 `app_led.c`、`bsp_key.c`、`bsp_tick.c`、`bsp_led.c`、`bsp_beep.c` 一起加进 USER 组。
2. **头文件路径**：Options → C/C++ → Include Paths 里加 `..\..\User\zhongduan`。现在只有 `..\..\User`，不加上这级会报 `cannot open source input file "app_led.h"`。
3. **FWLB 组**：加 `..\..\Libraries\FWlib\src\stm32f10x_exti.c`。漏了会报 `undefined symbol EXTI_Init` —— 原来那套轮询程序不需要它，所以工程里没加。
4. **一次只挂一套实验**：USER 组里同时出现 `User\LED_Modular\app_led.c` 和 `zhongduan\app_led.c` 会重复定义，也会有两个 `main()`。切换实验就整组替换，别叠加。

## 上手检查

- 编译 0 error 后下载，上电显示"红"，500ms 后开始按表循环。
- 快速连点 K1：每次点按翻转一次，不漏也不连跳。
- 按住 K1 不松：只翻转一次（上升沿触发，不是电平触发）。
- 想更"跟手"：改 `bsp_key.h` 里的 `KEY_DEBOUNCE_MS`（10~20 都合适）。
- 若实验要求"全程不用定时器"：把 `Tick_Init()` 换成软件延时、节拍回到调用次数累加，只留 EXTI 按键中断，功能一样，只是 500ms 会不准。