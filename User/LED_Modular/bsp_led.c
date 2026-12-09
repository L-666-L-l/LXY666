/**
  ******************************************************************************
  * @file    bsp_led.c
  * @brief   RGB LED 驱动（PB5 红 / PB0 绿 / PB1 蓝，共阳极，低电平点亮）
  ******************************************************************************
  */
#include "bsp_led.h"

/* ------------------------------ 硬件相关宏 ------------------------------ */
#define LED_PORT        GPIOB
#define LED_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_R_PIN       GPIO_Pin_5
#define LED_G_PIN       GPIO_Pin_0
#define LED_B_PIN       GPIO_Pin_1
#define LED_ALL_PIN     (LED_R_PIN | LED_G_PIN | LED_B_PIN)

/* ------------------------------ 私有变量 -------------------------------- */
/* 颜色位 <-> 引脚 的对应表，改硬件只改这两张表 */
static const uint8_t  s_color_bit[3] = { LED_RED,   LED_GREEN,   LED_BLUE   };
static const uint16_t s_color_pin[3] = { LED_R_PIN, LED_G_PIN,   LED_B_PIN  };

/**
  * @brief  LED 引脚初始化：推挽输出，默认输出高电平（全灭）
  */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);

    LED_AllOff();
}

/**
  * @brief  点亮指定颜色
  * @param  color : 颜色掩码，可多位组合
  */
void LED_On(uint8_t color)
{
    uint8_t i;

    for (i = 0; i < 3; i++)
    {
        if (color & s_color_bit[i])
        {
            GPIO_ResetBits(LED_PORT, s_color_pin[i]);   /* 低电平点亮 */
        }
    }
}

/**
  * @brief  熄灭指定颜色
  * @param  color : 颜色掩码，可多位组合
  */
void LED_Off(uint8_t color)
{
    uint8_t i;

    for (i = 0; i < 3; i++)
    {
        if (color & s_color_bit[i])
        {
            GPIO_SetBits(LED_PORT, s_color_pin[i]);     /* 高电平熄灭 */
        }
    }
}

/**
  * @brief  翻转指定颜色
  * @param  color : 颜色掩码，可多位组合
  */
void LED_Toggle(uint8_t color)
{
    uint8_t i;

    for (i = 0; i < 3; i++)
    {
        if (color & s_color_bit[i])
        {
            LED_PORT->ODR ^= s_color_pin[i];            /* 输出寄存器取反 */
        }
    }
}

/**
  * @brief  三种颜色全部熄灭
  */
void LED_AllOff(void)
{
    GPIO_SetBits(LED_PORT, LED_ALL_PIN);
}

/**
  * @brief  按掩码整体刷新三色，未置位的颜色自动熄灭
  * @param  mask : 想点亮的颜色组合
  */
void LED_SetMask(uint8_t mask)
{
    uint8_t i;

    for (i = 0; i < 3; i++)
    {
        if (mask & s_color_bit[i])
        {
            GPIO_ResetBits(LED_PORT, s_color_pin[i]);
        }
        else
        {
            GPIO_SetBits(LED_PORT, s_color_pin[i]);
        }
    }
}
