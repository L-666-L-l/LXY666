/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   按键驱动（PA0 / PC13，下拉输入，按下为高电平）
  * @note    Key_Scan() 采用"边沿检测"方式：只在上一次松开、本次按下时返回事件，
  *          因此不会因为一直按住而重复触发。调用周期 10ms 本身就起到消抖作用。
  ******************************************************************************
  */
#include "bsp_key.h"

/* ------------------------------ 硬件相关宏 ------------------------------ */
#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0
#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13
#define KEY_GPIO_CLK    (RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC)

/* 读电平：按下 = 1 */
#define KEY1_IS_DOWN()  (((KEY1_PORT->IDR & KEY1_PIN) != 0) ? 1 : 0)
#define KEY2_IS_DOWN()  (((KEY2_PORT->IDR & KEY2_PIN) != 0) ? 1 : 0)

/**
  * @brief  按键引脚初始化：下拉输入（按下为高电平）
  */
void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;     /* 下拉输入 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);
}

/**
  * @brief  按键扫描（非阻塞）
  * @retval 0 表示无按键；否则为 KEY1_EVENT / KEY2_EVENT 的按位或
  */
uint8_t Key_Scan(void)
{
    static uint8_t s_last_state = 0;    /* 上一次采样的按键状态 */
    uint8_t now_state = 0;
    uint8_t event;

    if (KEY1_IS_DOWN())
    {
        now_state |= KEY1_EVENT;
    }
    if (KEY2_IS_DOWN())
    {
        now_state |= KEY2_EVENT;
    }

    event = (uint8_t)(now_state & (~s_last_state));   /* 本次按下 & 上次未按下 */
    s_last_state = now_state;

    return event;
}
