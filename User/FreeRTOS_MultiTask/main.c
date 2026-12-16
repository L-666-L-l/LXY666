/**
  ******************************************************************************
  * @file    main.c
  * @brief   FreeRTOS 多任务版程序入口：只做"初始化 + 建任务 + 启动调度器"
  *
  *          和裸机版的根本区别：
  *            裸机版  main() 里的 while(1) 是一个"大任务"，
  *                    点灯、按键、串口、传感器全靠轮询挨个调用；
  *            FreeRTOS 把这一个 while(1) 拆成 5 个独立任务，
  *                    main() 初始化完就交权给调度器，永不返回。
  *
  *          上电顺序（顺序错了会死机，别随便调）：
  *            1. NVIC 优先级分组 —— 必须是 4 位全抢占，FreeRTOS 的硬性要求
  *            2. 外设初始化     —— GPIO / EXTI / USART / DHT11，此时还没开调度
  *            3. App_Init()     —— 建队列、恢复默认状态（"通道先通，再上人"）
  *            4. App_CreateTasks() —— 创建 5 个任务，此时它们只是"就绪"
  *            5. vTaskStartScheduler() —— 真正开始抢占式调度
  ******************************************************************************
  */
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"
#include "app_task.h"

int main(void)
{
    /* ---- 1. 中断优先级分组：4 位全部用作抢占优先级 ---- */
    /* FreeRTOS 靠抢占优先级判断"能不能调 API"，分组必须是 NVIC_PriorityGroup_4；
       如果沿用裸机版的 Group_2，中断里调 FromISR 函数会踩到内核断言 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    /* ---- 2. 外设初始化（调度器还没启动，这里还是"裸机"环境） ---- */
    LED_Init();         /* PB5/PB0/PB1 三色 LED，默认全灭 */
    BEEP_Init();        /* PA8 蜂鸣器，默认不响      */
    Key_Init();         /* K1=PA0 / K2=PC13，EXTI + 建按键队列 */
    Uart_Init();        /* USART1 115200，RXNE 中断 + 建接收队列 */
    DHT11_Init();       /* PB9 单总线，初始化 DWT 微秒延时 */

    /* ---- 3. 应用层准备：队列 + 默认状态 ---- */
    App_Init();

    /* ---- 4. 创建任务 ---- */
    App_CreateTasks();

    /* ---- 5. 启动调度器：正常情况下这一句永不返回 ---- */
    vTaskStartScheduler();

    /* 能走到这里只有一种可能：堆不够，连空闲任务都没建起来 */
    for (;;)
    {
    }
}
