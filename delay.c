#include "delay.h"

/* 毫秒计数，每 1ms 由 SysTick 中断加 1。
   必须加 volatile：它在中断里被修改，在主循环里被读取 */
static volatile uint32_t s_tick_ms = 0;

/*
 * 说明：SystemCoreClock = 72MHz（F103 跑满 72M 时）
 * SysTick_Config(72000000/1000) = 每 72000 个内核时钟进一次中断 = 1ms
 */
void Delay_Init(void)
{
    if (SysTick_Config(SystemCoreClock / 1000))
    {
        /* 配置失败（重装载值超出 24 位），停在这里 */
        while (1)
        {
        }
    }

    /* SysTick 优先级设最低，别去抢串口等中断的时间 */
    NVIC_SetPriority(SysTick_IRQn, 15);
}

uint32_t Delay_GetTick(void)
{
    return s_tick_ms;
}

/*
 * 阻塞延时：Delay_a(100) = 100ms
 * 用"当前 - 起点 >= ms"的写法，即使计数溢出回绕也正确
 */
void Delay_a(uint32_t ms)
{
    uint32_t start = s_tick_ms;

    while ((s_tick_ms - start) < ms)
    {
        /* 空等，靠 SysTick 中断把 s_tick_ms 加上去 */
    }
}

/*
 * 非阻塞超时判断（状态机用这个，不占 CPU、不卡别的任务）
 */
uint8_t Delay_Elapsed(uint32_t start, uint32_t ms)
{
    if ((s_tick_ms - start) >= ms)
    {
        return 1;
    }
    return 0;
}

/* SysTick 中断服务函数，每 1ms 进一次
   注意：如果 stm32f10x_it.c 里已经写了空的 SysTick_Handler，
        请把它删掉或注释掉，否则会重复定义报错 */
void SysTick_Handler(void)
{
    s_tick_ms++;
}