# LED_Modular —— RGB 七种花色（K1 控制亮灭）

野火指南者 STM32F103VET6，标准外设库工程，可直接用 Keil 打开
`Project/RVMDK（uv4）/LED_Modular.uvprojx`。

## 功能

- 花色循环：`红 → 绿 → 蓝 → 红绿 → 红蓝 → 绿蓝 → 红绿蓝`，每种停留 500ms，一轮 3.5 秒。
- **K1（PA0）**：按一下全灭，再按一下从当前花色继续。
- 不使用定时器，节拍由 `bsp_delay.c` 里的空循环延时提供。

## 目录（野火标准结构）

```
LED_Modular/
├── Libraries/          CMSIS + 标准外设库（FWlib）
├── Listing/            编译列表文件（Keil 自动生成，已 gitignore）
├── Output/             hex / obj 输出目录（Keil 自动生成，已 gitignore）
├── Project/RVMDK（uv4）/ LED_Modular.uvprojx
└── User/
    ├── main.c          入口：初始化 + 10ms 调度
    ├── app_led.c/.h    花色表与状态机
    ├── bsp_led.c/.h    RGB LED 驱动（颜色掩码接口）
    ├── bsp_key.c/.h    按键边沿扫描
    ├── bsp_delay.c/.h  软件延时
    └── stm32f10x_conf.h / stm32f10x_it.c/.h
```

## 引脚

| 器件 | 引脚 | 有效电平 |
| --- | --- | --- |
| 红 LED | PB5 | 低电平点亮（共阳极） |
| 绿 LED | PB0 | 低电平点亮 |
| 蓝 LED | PB1 | 低电平点亮 |
| K1 | PA0 | 按下为高 |

## 打开与编译

1. 双击 `Project/RVMDK（uv4）/LED_Modular.uvprojx`。
2. 直接 Build（已配好头文件路径与文件组）。
3. 换花色速度：改 `User/app_led.h` 里的 `APP_LED_STEP_MS`。
