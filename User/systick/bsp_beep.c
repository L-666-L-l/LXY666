/**
  ******************************************************************************
  * @file    bsp_beep.c
  * @brief   蜂鸣器驱动（PA8，PNP 三极管驱动，低电平响）
  ******************************************************************************
  */
#include "bsp_beep.h"

/* ------------------------------ 硬件相关宏 ------------------------------ */
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8
#define BEEP_GPIO_CLK   RCC_APB2Periph_GPIOA

/**
  * @brief  蜂鸣器引脚初始化：推挽输出，默认输出高电平（不响）
  */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    BEEP_Off();
}

/**
  * @brief  蜂鸣器开始响
  */
void BEEP_On(void)
{
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
}

/**
  * @brief  蜂鸣器停止响
  */
void BEEP_Off(void)
{
    GPIO_SetBits(BEEP_PORT, BEEP_PIN);
}

/**
  * @brief  翻转蜂鸣器状态
  */
void BEEP_Toggle(void)
{
    BEEP_PORT->ODR ^= BEEP_PIN;
}
