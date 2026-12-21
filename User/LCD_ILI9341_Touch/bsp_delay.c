/**
  ******************************************************************************
  * @file    bsp_delay.c
  * @brief   Millisecond and microsecond time base.
  *
  *          Two independent sources are used on purpose:
  *            - SysTick, reloaded every 1 ms, feeds Delay_ms() and GetTick().
  *              Stretching the SysTick reload register for microsecond delays
  *              (the usual trick) would corrupt the millisecond tick, and the
  *              touch driver needs both at the same time.
  *            - The DWT cycle counter counts core clocks, so Delay_us() is a
  *              plain compare against CYCCNT and does not depend on the
  *              compiler optimisation level or on loop unrolling.
  ******************************************************************************
  */
#include "bsp_delay.h"

/* The CoreSight debug block is not exposed by every CMSIS release, so the two
   registers of the cycle counter are addressed directly from the memory map. */
#define REG_DEMCR            (*(volatile uint32_t *)0xE000EDFCUL)
#define REG_DWT_CTRL         (*(volatile uint32_t *)0xE0001000UL)
#define REG_DWT_CYCCNT       (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR_TRCENA         (1UL << 24)    /* enable the trace and debug block */
#define DWT_CTRL_CYCCNTENA   (1UL << 0)     /* start the cycle counter         */

static volatile uint32_t s_ms_ticks = 0;

/* number of core cycles that make up one microsecond */
static uint32_t s_cycles_per_us = 72;

/**
  * @brief  Start the millisecond tick and the cycle counter.
  */
void Delay_Init(void)
{
    SystemCoreClockUpdate();

    s_ms_ticks      = 0;
    s_cycles_per_us = SystemCoreClock / 1000000U;

    /* 1 ms SysTick interrupt, clocked directly from HCLK */
    SysTick_Config(SystemCoreClock / 1000U);

    /* enable the trace block and start the free running cycle counter */
    REG_DEMCR     |= DEMCR_TRCENA;
    REG_DWT_CYCCNT = 0;
    REG_DWT_CTRL  |= DWT_CTRL_CYCCNTENA;
}

/**
  * @brief  SysTick handler, entered every millisecond.
  */
void SysTick_Handler(void)
{
    s_ms_ticks++;
}

/**
  * @brief  Milliseconds elapsed since Delay_Init().
  */
uint32_t GetTick(void)
{
    return s_ms_ticks;
}

/**
  * @brief  Wait for a number of microseconds using the cycle counter.
  *
  * @param  us : microseconds to wait
  */
void Delay_us(uint32_t us)
{
    uint32_t start;
    uint32_t ticks;

    if (us == 0)
    {
        return;
    }

    ticks = us * s_cycles_per_us;
    start = REG_DWT_CYCCNT;

    /* the comparison survives one wrap of the 32 bit counter */
    while ((REG_DWT_CYCCNT - start) < ticks)
    {
        /* spin */
    }
}

/**
  * @brief  Wait for a number of milliseconds.
  *
  * @param  ms : milliseconds to wait
  */
void Delay_ms(uint32_t ms)
{
    uint32_t start = s_ms_ticks;

    while ((s_ms_ticks - start) < ms)
    {
        /* the SysTick interrupt advances the counter */
    }
}
