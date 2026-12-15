# 1234usart —— Task06 串口命令控制（1 红灯亮 / 2 灭 / 3 蜂鸣器响 / 4 停）

位置：`D:\lxy\xxx\Demo_Code\User\1234usart`
新建的一套自包含文件，`LED_Modular`、`zhongduan`、`chuankou`、`systick`、`lll`、`BEEP_SOS` 全部原样未动。

## 功能

电脑用**野火多功能调试助手**（或任意串口助手）发一个字符，板子立即执行并回一行确认：

| 电脑发送 | 硬件动作 | 板子回复 |
|---|---|---|
| `1` | 红灯 PB5 亮 | `RED ON` |
| `2` | 红灯 PB5 灭 | `RED OFF` |
| `3` | 蜂鸣器 PA8 响 | `BEEP ON` |
| `4` | 蜂鸣器 PA8 停 | `BEEP OFF` |
| `?` | — | `STATE: RED=ON BEEP=OFF` |
| 其他字符 | — | `unknown cmd: x` |
| CR / LF | 无动作 | 忽略 |

上电（或按复位键）后串口第一屏就是命令菜单：

```
=== Task06 USART1 command control ===
Baud 115200 8-N-1.  Commands:
 1 -> RED ON    2 -> RED OFF
 3 -> BEEP ON   4 -> BEEP OFF
```

## 串口设置

**COM 口按设备管理器里的号（板载 CH340），波特率 115200，8 数据位，无校验，1 停止位，不用流控**，发送时**不要勾"十六进制发送"**、也不要勾"加回车换行"——程序对 CR/LF 已经做了忽略，加不加都行。

## 文件清单（10 个）

| 文件 | 作用 | 状态 |
|---|---|---|
| `main.c` | 入口：初始化 + `while(1) App_CmdTask()` | 新写 |
| `app_cmd.c/.h` | 命令表、状态记录、菜单与回显 | 新写 |
| `bsp_usart.c/.h` | USART1 115200，RXNE 中断 + 64 字节环形缓冲 | 沿用 chuankou 版 |
| `bsp_led.c/.h` | PB5 红 / PB0 绿 / PB1 蓝，共阳极低电平亮 | 原样复制 |
| `bsp_beep.c/.h` | PA8，PNP 三极管，低电平响 | 原样复制 |

本工程**不需要** `bsp_key`、`bsp_tick`、`bsp_delay`。

## 工作原理（三点）

1. **接收不阻塞**：`USART1_IRQHandler` 收到一个字节就塞进 64 字节环形缓冲，主循环用 `Uart_ReadByte()` 慢慢取。命令来得再快也不会把中断卡死。
2. **命令解析就是查表式 switch**：`'1'`～`'4'` 分别对应 `LED_On(LED_RED)`、`LED_Off(LED_RED)`、`BEEP_On()`、`BEEP_Off()`，每执行一条顺手回一行，方便在助手上确认板子真的收到了。
3. **上电先等 100ms 再打菜单**：CH340 枚举比单片机慢，不等的话第一行容易被上位机漏掉。

## 接进 Keil 工程

1. USER 组加这 4 个 `.c`：`..\..\User\1234usart\main.c`、`app_cmd.c`、`bsp_usart.c`、`bsp_led.c`、`bsp_beep.c`（共 5 个）。
2. Options → C/C++ → Include Paths 加 `..\..\User\1234usart`。
3. **FWLB 组必须补** `..\..\Libraries\FWlib\src\stm32f10x_usart.c`，否则报 `undefined symbol USART_Init`。
4. **一次只挂一套**：别和 `chuankou`、`systick` 等目录里的 `main.c`、`bsp_usart.c` 同时挂，会重复定义。

## 上手检查

- 下载后按一下复位键，助手上应出现那 4 行菜单。
- 发 `1`：红灯亮，回 `RED ON`；发 `2`：红灯灭，回 `RED OFF`。
- 发 `3`：蜂鸣器响；发 `4`：停。
- 发 `?`：回当前状态，用来确认灯和蜂鸣器的实际开关状态。
- 灯不亮先看原理图：红 LED 是 PB5、共阳极，**低电平点亮**；蜂鸣器 PA8 经 S8550 PNP，**低电平响**。硬件对得上还不动，就查 `stm32f10x_usart.c` 有没有加进工程。
