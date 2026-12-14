# chuankou —— LED 花色显示 + 串口通信（外部中断版）

位置：`D:\lxy\xxx\Demo_Code\User\chuankou`
独立一套，自包含，不覆盖、不引用 `User` 下其他实验的文件。

## 功能

- PA0(K1) / PC13(K2) 走 **EXTI 外部中断**：按下即进中断，微秒级记录事件。
- PB5/PB0/PB1 三色灯按 **红 → 绿 → 蓝 → 红绿 → 红蓝 → 绿蓝 → 红绿蓝** 循环，每 500ms 换一种（SysTick 1ms 时基）。
- K1：显示 / 全部熄灭（关灯时蜂鸣器一并停，K2 状态记住）；K2：蜂鸣器 PA8 响 / 停。
- **USART1（PA9=TX、PA10=RX）115200 8-N-1**：向电脑上报状态，接收电脑命令。

## 串口行为

开机 / 按复位键后，电脑的串口助手第一行看到：

```
reset
STATE: display=ON beep=OFF pattern=RED (1/7)
```

之后每次换色上报 `LED: GREEN`，按键上报 `K1: display OFF` / `K2: beep ON` 这类。

电脑发给板子（串口助手发送框）：

| 输入 | 效果 |
|---|---|
| `1` | 同 K1：显示 / 熄灭 翻转 |
| `2` | 同 K2：蜂鸣器 响 / 停 翻转 |
| `?` | 回一行当前状态 |
| 其他任意字符 | 原样回显 `RX: x`，证明接收通路正常 |
| CR / LF | 忽略，不回显 |

上位机设置：**COM 口按设备管理器里的号（CH340），波特率 115200，8 数据位，无校验，1 停止位，不用流控**。

## 文件清单

| 文件 | 作用 | 状态 |
|---|---|---|
| `main.c` | 入口，初始化 + 死循环调 `App_LedTask()` | 未改 |
| `app_led.c/.h` | 花色表、K1/K2 逻辑、串口收发与命令解析 | 改（加串口） |
| `bsp_usart.c/.h` | USART1 115200，RXNE 中断 + 64 字节环形缓冲 | 新增 |
| `bsp_key.c/.h` | EXTI0 / EXTI15_10 中断服务函数 + 时间戳消抖 | 未改 |
| `bsp_tick.c/.h` | SysTick 1ms 时基 | 未改 |
| `bsp_led.c/.h` | PB5 红 / PB0 绿 / PB1 蓝，共阳极低电平亮 | 未改 |
| `bsp_beep.c/.h` | PA8，PNP 三极管，低电平响 | 未改 |

没有 `bsp_delay.c/h`，本版不需要。

## 接进这个 Keil 工程（关键，别漏）

1. **USER 组**：`main.c` 的路径改成 `..\..\User\chuankou\main.c`；再把 `app_led.c`、`bsp_key.c`、`bsp_tick.c`、`bsp_usart.c`、`bsp_led.c`、`bsp_beep.c` 一起加进 USER 组。
2. **头文件路径**：Options → C/C++ → Include Paths 加 `..\..\User\chuankou`，否则报 `cannot open source input file "app_led.h"`。
3. **FWLB 组补两个库文件**（原来那套轮询程序用不到，工程里没有）：
   - `..\..\Libraries\FWlib\src\stm32f10x_exti.c` —— 否则 `undefined symbol EXTI_Init`
   - `..\..\Libraries\FWlib\src\stm32f10x_usart.c` —— 否则 `undefined symbol USART_Init`
4. **一次只挂一套实验**：USER 组里别同时出现 `chuankou\app_led.c` 和 `zhongduan\app_led.c`，会重复定义且有两个 `main()`。

## 上手检查

- 编译 0 error 后下载，串口助手一开就能看到 `reset`。
- 打字随便发一个字符，回 `RX: x`；发 `?` 回状态；发 `1` 灯灭、再发 `1` 灯亮。
- 按一下板上的复位键，串口立刻又出现一行 `reset` —— 这就是"点 reset 发 reset"。
- 收到的中文/乱码不用管，代码里只发 ASCII。

## 两个注意点

- **TX 用阻塞发送**：115200 下一个字符约 87µs，一整行约 1~2ms，对按键响应无感。若以后要打大段数据，再改成 TXE 中断 + 发送缓冲。
- **缓冲区满了丢新字节**：主循环如果被长延时卡住，串口来的数据会丢；本工程主循环不阻塞，正常不会满。