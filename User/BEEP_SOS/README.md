# BEEP_SOS —— 蜂鸣器 SOS 报警（K2 控制响停）

野火指南者 STM32F103VET6，标准外设库工程，可直接用 Keil 打开
`Project/RVMDK（uv4）/BEEP_SOS.uvprojx`。

## 功能

- 蜂鸣器循环播放摩尔斯 SOS：`· · · - - - · · ·`，单位 200ms，一轮约 6.8 秒。
- 上电先"滴"100ms 做自检。
- **K2（PC13）**：按一下开始 SOS，再按一下静音。

## 时序

| 段落 | 含义 | 时序（ms） |
| --- | --- | --- |
| S | `· · ·` | 响200 停200 响200 停200 响200 停**600** |
| O | `- - -` | 响600 停200 响600 停200 响600 停**600** |
| S | `· · ·` | 响200 停200 响200 停200 响200 停**1400** |

节奏表在 `User/beep.c` 的 `s_sos_pattern[]`，偶数项响、奇数项停，单位是 `1u`。

## 目录（野火标准结构）

```
BEEP_SOS/
├── Libraries/          CMSIS + 标准外设库（FWlib）
├── Listing/            Keil 自动生成
├── Output/             Keil 自动生成
├── Project/RVMDK（uv4）/ BEEP_SOS.uvprojx
└── User/
    ├── main.c          入口
    ├── beep.c/.h       蜂鸣器驱动 + SOS 状态机
    ├── delay.c/.h      SysTick 1ms 时基
    └── stm32f10x_conf.h / stm32f10x_it.c/.h
```

## 引脚

| 器件 | 引脚 | 有效电平 |
| --- | --- | --- |
| 蜂鸣器 | PA8 → R19(1K) → Q4(S8550) | 高电平响 |
| K2 | PC13 | 按下为高 |

极性不符时改 `User/beep.c` 里的 `BEEP_ACTIVE_LEVEL`。

## 打开与编译

1. 双击 `Project/RVMDK（uv4）/BEEP_SOS.uvprojx`。
2. 直接 Build。
3. **注意**：`SysTick_Handler` 在 `delay.c` 中实现，`stm32f10x_it.c` 里那一份已经注释掉，不要取消注释，否则重复定义。
4. 改快慢：`User/beep.h` 的 `BEEP_SOS_UNIT_MS_DEFAULT`（默认 200ms）。
