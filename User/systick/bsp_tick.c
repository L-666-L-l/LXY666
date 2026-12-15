/**
  ******************************************************************************
  * @file    bsp_tick.c
  * @brief   1ms 系统时基实现（SysTick 定时器）
  * @note    只用 SysTick 的 24 位递减计数器，不占用 TIM2~TIM7 任何硬件定时器。
  ******************************************************************************
  */
#include "bsp_tick.h"

/* 毫秒计数：查询方式下由 Tick_Service() 加 1，中断方式下由 ISR 加 1 */
static volatile uint32_t s_ms = 0;

/**
  * @brief  启动 SysTick，周期 1ms
  * @note   LOAD = 主频/1000 - 1（72MHz 下为 71999），
  *         VAL 清零后下一个时钟节拍从满值开始重新递减。
  */
void Tick_Init(void)
{
    s_ms = 0;

    SysTick->LOAD = (uint32_t)(SystemCoreClock / 1000U) - 1U;
    SysTick->VAL  = 0;

#if TICK_USE_INTERRUPT
    NVIC_SetPriority(SysTick_IRQn, 0x0FU);        /* 最低优先级，不抢别中断 */
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk    /* 时钟源 = AHB(72MHz)     */
                  | SysTick_CTRL_TICKINT_Msk      /* 计数到 0 产生中断       */
                  | SysTick_CTRL_ENABLE_Msk;      /* 启动                    */
#else
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk
                  | SysTick_CTRL_ENABLE_Msk;      /* 不开 TICKINT，纯计数器  */
#endif
}

#if TICK_USE_INTERRUPT

/**
  * @brief  SysTick 中断服务函数（1ms 一次）
  */
void SysTick_Handler(void)
{
    s_ms++;
}

/**
  * @brief  中断方式下不需要刷新，留空只为让 main() 的调用代码保持一致
  */
void Tick_Service(void)
{
}

#else

/**
  * @brief  查询方式：计数器递减到 0 时 COUNTFLAG 置 1，读一次 CTRL 自动清零
  * @note   主循环必须高频调用（本工程主循环没有阻塞，调用间隔约几微秒），
  *         万一主循环被卡住超过 1ms，这一毫秒会被合并掉，计时变慢。
  */
void Tick_Service(void)
{
    if ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) != 0U)
    {
        s_ms++;
    }
}

#endif

/**
  * @brief  读当前毫秒数
  * @note   32 位变量在 Cortex-M3 上读写是原子的，主循环读它无需关中断；
  *         约 49.7 天回绕一次，减法比较写法能自然跨过回绕点。
  */
uint32_t Tick_Get(void)
{
    Tick_Service();

    return s_ms;
}

/**
  * @brief  非阻塞定时：距离上次记录是否已经过去 ms 毫秒
  * @param  last : 记录上一次时刻的变量地址，到期后自动更新为当前时刻
  * @param  ms   : 定时长度（ms）
  * @retval 1 = 到期，0 = 还没到
  */
uint8_t Tick_Elapsed(uint32_t *last, uint32_t ms)
{
    uint32_t now = Tick_Get();

    if ((uint32_t)(now - *last) >= ms)
    {
        *last = now;
        return 1;
    }

    return 0;
}

/**
  * @brief  基于时基的阻塞延时
  * @note   本工程主循环已经不需要它，留作调试或以后扩展用。
  */
void Tick_DelayMs(uint32_t ms)
{
    uint32_t start = Tick_Get();

    while ((uint32_t)(Tick_Get() - start) < ms)
    {
    }
}
