/**
  ******************************************************************************
  * @file    bsp_tick.c
  * @brief   1ms 系统时基实现（SysTick 中断）
  ******************************************************************************
  */
#include "bsp_tick.h"

/* 毫秒计数：只在 SysTick 中断里加 1，主循环里只读 */
static volatile uint32_t s_ms = 0;

/**
  * @brief  启动 SysTick：每 1ms 中断一次
  */
void Tick_Init(void)
{
    /* 重装载值 = 主频 / 1000，即 1ms。
       72MHz 下为 72000，未超出 SysTick 的 24 位计数量程 */
    SysTick_Config(SystemCoreClock / 1000);
    s_ms = 0;
}

/**
  * @brief  SysTick 中断服务函数（1ms 进入一次）
  */
void SysTick_Handler(void)
{
    s_ms++;
}

/**
  * @brief  读当前毫秒计数
  * @note   32 位变量在 Cortex-M3 上读写是原子的，主循环读它不需要关中断
  */
uint32_t Tick_Get(void)
{
    return s_ms;
}

/**
  * @brief  阻塞延时（内部用 __WFI 睡眠，CPU 不空转，中断照常响应）
  * @note   本工程主循环已不需要它，仅留作调试或以后扩展用
  */
void Tick_DelayMs(uint32_t ms)
{
    uint32_t start = s_ms;

    while ((uint32_t)(s_ms - start) < ms)
    {
        __WFI();                        /* 等下一个中断（SysTick 或按键） */
    }
}