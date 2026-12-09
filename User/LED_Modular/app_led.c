/**
  ******************************************************************************
  * @file    app_led.c
  * @brief   LED 花色显示应用层
  *          花色顺序：红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝 -> 红绿蓝（循环）
  *          K1(PA0)  : 花色显示 / 全部熄灭
  *          K2(PC13) : 蜂鸣器 响 / 停
  *          全程不使用定时器，节拍靠 App_LedTask() 的调用次数累加得到
  ******************************************************************************
  */
#include "app_led.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"

/* ------------------------------ 可调参数 -------------------------------- */
/* 多少个任务周期换一种花色：50 * 10ms = 500ms */
#define APP_STEP_TICKS      50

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
static uint16_t s_tick       = 0;   /* 软件节拍计数                       */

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
  * @brief  应用初始化：外设初始化 + 恢复初始状态
  */
void App_LedInit(void)
{
    LED_Init();
    BEEP_Init();
    Key_Init();

    s_step        = 0;
    s_led_enable  = 1;
    s_beep_enable = 0;
    s_tick        = 0;

    App_ShowPattern(s_step);            /* 上电先显示第一组：红 */
}

/**
  * @brief  周期任务，由 main() 每 APP_TASK_PERIOD_MS 调用一次
  */
void App_LedTask(void)
{
    uint8_t key_event = Key_Scan();

    /* ---------------- 1. 按键处理 ---------------- */
    if (key_event & KEY1_EVENT)                     /* K1：显示 / 熄灭 */
    {
        s_led_enable = (uint8_t)(!s_led_enable);
        s_tick = 0;                                 /* 恢复时从当前花色重新计时 */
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

    /* ---------------- 3. 花色循环（软件计时，不用定时器） ---------------- */
    s_tick++;
    if (s_tick >= APP_STEP_TICKS)
    {
        s_tick = 0;
        s_step = (uint8_t)((s_step + 1) % PATTERN_NUM);   /* 到末尾自动回到红绿蓝 */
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
