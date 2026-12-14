/**
  ******************************************************************************
  * @file    app_led.c
  * @brief   LED 花色显示应用层（中断版）
  *          花色顺序：红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝 -> 红绿蓝（循环）
  *          K1(PA0 / EXTI0)   : 花色显示 / 全部熄灭
  *          K2(PC13 / EXTI13) : 蜂鸣器 响 / 停
  *
  *          与旧版的区别：
  *          旧版靠 Delay_ms(10) 造节拍、每 10ms 扫一次键，最坏要等一个周期才响应；
  *          新版把"按键按下"交给外部中断，把"500ms 换色"交给 SysTick 时基，
  *          主循环空转，按键一按下立刻取到事件，灯马上变。
  ******************************************************************************
  */
#include "app_led.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_tick.h"

/* ------------------------------ 花色表 ---------------------------------- */
/* 每项是一个颜色掩码，想改顺序/组合只改这张表 */
static const uint8_t s_pattern[] =
{
    LED_RED,                            /* 红     */
    LED_GREEN,                          /*   绿   */
    LED_BLUE,                           /*     蓝 */
    LED_RED | LED_GREEN,                /* 红  绿 */
    LED_RED | LED_BLUE,                 /* 红  蓝 */
    LED_GREEN | LED_BLUE,               /*   绿蓝 */
    LED_RED | LED_GREEN | LED_BLUE      /* 红绿蓝 */
};

#define PATTERN_NUM     (sizeof(s_pattern) / sizeof(s_pattern[0]))

/* ------------------------------ 运行时状态 ------------------------------ */
static uint8_t  s_step       = 0;   /* 当前花色序号                       */
static uint8_t  s_led_enable = 1;   /* K1 控制：1=显示中  0=全部熄灭      */
static uint8_t  s_beep_enable = 0;  /* K2 控制：1=蜂鸣器响 0=停           */
static uint32_t s_step_tick  = 0;   /* 上一次换花色的时刻（ms）           */

/**
  * @brief  输出指定序号的花色
  */
static void App_ShowPattern(uint8_t index)
{
    if (index >= PATTERN_NUM)
    {
        index = 0;
    }

    LED_SetMask(s_pattern[index]);
}

/**
  * @brief  应用初始化：中断分组 + 外设初始化 + 恢复初始状态
  * @note   顺序不能乱：先立时基（按键消抖要用），再开按键中断
  */
void App_LedInit(void)
{
    /* 2 位抢占 + 2 位子优先级，后面 NVIC 里的数值都按这个分组解释 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    LED_Init();
    BEEP_Init();
    Tick_Init();                        /* SysTick 1ms 时基 */
    Key_Init();                         /* EXTI0 / EXTI15_10 中断 */

    s_step        = 0;
    s_led_enable  = 1;
    s_beep_enable = 0;
    s_step_tick   = Tick_Get();

    App_ShowPattern(s_step);            /* 上电先显示第一组：红 */
}

/**
  * @brief  主循环任务：不再有固定调用周期，由 while(1) 全速调用
  */
void App_LedTask(void)
{
    uint8_t key_event = Key_GetEvent();

    /* ---------------- 1. 按键处理（事件来自中断） ---------------- */
    if (key_event & KEY1_EVENT)                     /* K1：显示 / 熄灭 */
    {
        s_led_enable = (uint8_t)(!s_led_enable);
        s_step_tick  = Tick_Get();                  /* 恢复时从当前花色重新计时 */
    }

    if (key_event & KEY2_EVENT)                     /* K2：蜂鸣器 响 / 停 */
    {
        s_beep_enable = (uint8_t)(!s_beep_enable);
    }

    /* ---------------- 2. 显示被关闭 ---------------- */
    if (!s_led_enable)
    {
        LED_AllOff();
        BEEP_Off();                                 /* 灯不显示时蜂鸣器一并停 */
        return;
    }

    /* ---------------- 3. 花色循环（SysTick 硬件计时） ---------------- */
    if ((uint32_t)(Tick_Get() - s_step_tick) >= APP_STEP_MS)
    {
        s_step_tick = Tick_Get();
        s_step = (uint8_t)((s_step + 1) % PATTERN_NUM);   /* 到末尾自动回到红 */
        App_ShowPattern(s_step);
    }

    /* ---------------- 4. 蜂鸣器输出 ---------------- */
    if (s_beep_enable)
    {
        BEEP_On();
    }
    else
    {
        BEEP_Off();
    }
}