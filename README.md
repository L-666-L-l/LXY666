# 野火指南者 蜂鸣器 响/停交替（标准库 + 状态机 + 滴答延时）

开发板：野火 STM32-F103VE 指南者（STM32F103VET6）
库：STM32F10x 标准外设库（StdPeriph）
编译：Keil MDK，启动文件 `startup_stm32f10x_hd.s`，宏 `USE_STDPERIPH_DRIVER, STM32F10X_HD`

## 文件说明

| 文件 | 作用 |
| --- | --- |
| `delay.h` / `delay.c` | SysTick 1ms 滴答计时；`Delay_a(100)` = 阻塞延时 100ms；`Delay_Elapsed()` 非阻塞超时判断 |
| `beep.h` / `beep.c` | PA8 蜂鸣器驱动 + 响/停两状态的状态机 |
| `main.c` | 调用示例 |

## 硬件（依据原理图）

```
PA8 --R19(1K)-- Q4(S8550) 基极   基极另有 R12(10K) 下拉到地
                集电极 ---- BEEP1 引脚2
3V3 ------------------------ BEEP1 引脚1
飞线二极管 D6(IN4148) 并联在 BEEP1 两端做续流
```

低边开关：**PA8 输出高电平 → 三极管导通 → 蜂鸣器响**。
若实测相反，把 `beep.c` 里的 `BEEP_ACTIVE_LEVEL` 改成 0 即可。

## 使用步骤

1. 把 5 个文件加入 Keil 工程（`delay.c`、`beep.c` 加到 USER/APP 分组），头文件路径加上本目录。
2. **删除 `stm32f10x_it.c` 里原有的 `SysTick_Handler`**（本项目在 `delay.c` 中实现，否则重复定义报错）。
3. 编译下载。

## 修改节奏

```c
Beep_SetTime(200, 800);   /* 响 200ms，停 800ms */
```

- `Beep_Start()` / `Beep_Stop()`：启动 / 停止交替。
- 状态机在 `while(1)` 里调用 `Beep_Task()`，非阻塞，可与其他任务共存。

## 上传到 GitHub

双击 `upload_to_github.bat`：自动创建 `D:\lxy`、复制文件、`git init`、提交并推送到
`https://github.com/L-666-L-l/LXY666.git`。

首次推送会弹出 Git 凭据窗口，用浏览器登录 GitHub 账号即可（密码方式已不可用，需登录授权或 Personal Access Token）。