# FreeRTOS_MultiTask —— 把 5 个裸机实验合成一套多任务工程

位置：`D:\lxy\xxx\LXY666\User\FreeRTOS_MultiTask`（独立一套，不引用、不覆盖 `User` 下其他实验）
工程文件：`Project\FreeRTOS_MultiTask.uvprojx` —— 双击打开，直接 F7 编译、F8 下载，不用再手动加文件。
编译器实测：ARMCC V5.05，**0 Error 0 Warning**；Code 16.2KB，RAM 13.7KB（含 12KB 内核堆）。

## 一句话说清改了什么

裸机版是 `main()` 里一个 `while(1)` 大任务，点灯、按键、串口、传感器全靠挨个轮询；
现在这个 `while(1)` 被拆成 **5 个独立任务**，由调度器按优先级抢占式调度，
`main()` 初始化完就交权，再也不返回。

## 任务划分

| 任务 | 优先级 | 栈(字) | 触发方式 | 干什么 | 来自哪个实验 |
|---|---|---|---|---|---|
| `Task_DHT11` | 5 | 160 | `vTaskDelay` 2s | 读温湿度，写共享状态 | DHT11_USART |
| `Task_KEY` | 4 | 128 | 阻塞等按键队列 | K1 显示开关 / K2 蜂鸣器开关 | zhongduan、chuankou |
| `Task_CMD` | 3 | 160 | 阻塞等串口队列 | 解析 `1` `2` `?` `h` | 1234usart |
| `Task_LED` | 2 | 128 | `vTaskDelayUntil` 500ms | 7 组花色循环 + 蜂鸣器输出 | systick、chuankou |
| `Task_LOG` | 1 | 192 | 阻塞等日志队列 | 独占 USART1 发送 | 新增（统一出口） |

优先级不是随便排的：DHT11 的位时序最娇气（错 1µs 数据就废），必须最高；
日志最不着急，给最低，它被抢占也不影响功能。

## 任务之间怎么协作

```
EXTI0 / EXTI15_10 ──xQueueSendFromISR──► [按键队列8] ──► Task_KEY ─┐
USART1 RXNE       ──xQueueSendFromISR──► [串口队列64] ─► Task_CMD ─┤ 改 g_sys（临界区）
                                                                    ├──► Task_LED 读 g_sys 输出
Task_DHT11 ──写 g_sys──► 温湿度                                       │
所有任务 ──App_Log()──► [日志队列12] ──► Task_LOG ──► USART1 TX ◄─────┘
```

一句话原则：**中断只发消息，任务只处理消息，谁也不直接碰别人的硬件。**

## 和裸机版最关键的 4 个差别

1. **`NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4)`** —— 4 位全给抢占优先级，FreeRTOS 硬性要求。
   沿用裸机版的 `Group_2` 会让中断里调 `FromISR` 函数直接触发断言。
2. **SysTick 归内核了** —— `SysTick_Handler / SVC_Handler / PendSV_Handler` 三个名字在
   `FreeRTOSConfig.h` 里被改名映射到 `port.c`，所以 `stm32f10x_it.c` 里**一个都不能留**，
   否则链接报 Symbol Multiply Defined。本工程的 `stm32f10x_it.c` 只保留几个 Fault 异常。
3. **中断优先级必须 ≥5**（数值），本工程按键/串口都取 6。0~4 的中断不允许调任何 FreeRTOS API。
4. **延时全部换掉** —— `Delay_ms()` 换成 `vTaskDelay()`，等待期间 CPU 归别人；
   周期任务用 `vTaskDelayUntil()` 按绝对时刻排期，不会累积误差。

## 串口（USART1，PA9/PA10，115200 8-N-1）

上电后第一屏：

```
==== STM32F103 + FreeRTOS Multi Task ====
USART1 115200 8-N-1
K1=display  K2=beep  |  UART: 1 2 ? h
```

| 发送 | 效果 |
|---|---|
| `1` | 同 K1：花色显示 / 全灭 翻转 |
| `2` | 同 K2：蜂鸣器 响 / 停 翻转 |
| `?` | 回两行：当前 LED/BEEP/花色 + 温湿度 |
| `h` | 命令提示 |
| 其他字符 | 回 `unknown cmd: x` |
| CR / LF | 忽略 |

## 文件清单

| 文件 | 作用 | 与裸机版的差别 |
|---|---|---|
| `main.c` | 只做初始化 + 建任务 + 启动调度器 | 新增，`while(1)` 没了 |
| `app_task.c/.h` | 5 个任务的实现、优先级/栈定义、`g_sys` 共享状态 | 新增 |
| `bsp_key.c/.h` | K1=PA0 / K2=PC13，EXTI + 时间戳消抖 | 中断改发队列（`KEY_ID_K1/K2` 也挪到这里） |
| `bsp_usart.c/.h` | USART1 115200，RXNE 中断 | 64 字节环形缓冲 → FreeRTOS 队列 |
| `bsp_led.c/.h` | PB5 红 / PB0 绿 / PB1 蓝，共阳极低电平亮 | 未改 |
| `bsp_beep.c/.h` | PA8，PNP 驱动，低电平响 | 未改 |
| `bsp_dht11.c/.h` | PB9 单总线，40bit + 校验 | 延时改用 DWT 周期计数（SysTick 被内核占了） |
| `FreeRTOSConfig.h` | 内核裁剪配置 | 新增 |
| `stm32f10x_it.c` | 只留 NMI/HardFault 等异常 | 删掉了 SVC/PendSV/SysTick |

没有 `bsp_tick.c/h`、`bsp_delay.c/h` —— 时基和延时都由内核提供。

## 上手检查

1. 编译 0 error，下载后串口助手应看到上面那 3 行开机信息。
2. 灯每 500ms 换一种花色，串口同步打印 `LED: GREEN` 这类。
3. 按 K1 灯灭 / 再按亮；按 K2 蜂鸣器响 / 停，串口都有对应日志。
4. 发 `?` 回状态两行；等 2 秒会看到 `DHT11: Temp xxC Humi xx%`。
5. 拔掉 DHT11 再上电，应该打印 `DHT11: no response, check wiring` —— 说明任务没被拖死，仍在跑。

## 几个容易踩的坑

- **堆不够**：`configTOTAL_HEAP_SIZE` 是 12KB，5 个任务加 3 个队列约占 4.3KB。再加任务时先看这个值，
  分配失败会进 `vApplicationMallocFailedHook()` 死循环（打断点能看到）。
- **DHT11 读的时候不能被打断**：`Task_DHT11` 用 `vTaskSuspendAll()` 挂起调度器约 21ms，
  期间中断照常响应，但别的任务不切。所以它必须最高优先级，别把它调低。
- **串口只归 `Task_LOG` 发**：别的任务想输出就用 `App_Log("...")`，不要直接调 `Uart_SendString`，
  否则两个任务同时发会字符插花。
- **`vTaskDelay(0)` 不等于延时**：它只是让出一次 CPU，别拿它当"等一会儿"用。
- 裸机版的 `User\lll`、`chuankou` 等目录**原样没动**，想对比就打开原来的 `.uvprojx`。