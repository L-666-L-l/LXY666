/**
 ******************************************************************************
 * @file    bsp_dht11.c
 * @brief   DHT11 温湿度传感器驱动（单总线，STM32F103 标准外设库）
 *
 * 时序依据奥松电子 DHT11 说明书：
 *   - 主机起始信号：拉低 18~30ms，释放总线
 *   - 从机响应：低 83us + 高 87us
 *   - 数据位：低 54us 后，高 23~27us 为 0，高 68~74us 为 1
 *   - 一次返回 40bit：湿度高/低字节 + 温度高/低字节 + 校验字节
 *   - 采样间隔不得小于 2s
 *
 * 与裸机版的区别：延时不再依赖 bsp_tick，改成 DWT 周期计数器，
 * 这样和 FreeRTOS 的 SysTick（已被内核占用）彻底解耦。
 ******************************************************************************
 */
#include "bsp_dht11.h"

/* ------------------------- DWT 微秒级延时（自包含） ------------------------- */
/* 本工程用的 CMSIS（Libraries\CMSIS\core_cm3.h）是早期版本，只定义了 CoreDebug、
   没有 DWT，所以这里按 Cortex-M3 内核手册的固定地址自己映射用到的两个寄存器：
     DWT_CTRL   0xE0001000  bit0 = CYCCNTENA，置 1 后计数器开始跑
     DWT_CYCCNT 0xE0001004  每个 CPU 周期 +1，溢出自动回绕（无符号减法照样正确） */
#define DWT_CTRL_ADDR       (0xE0001000UL)
#define DWT_CYCCNT_ADDR     (0xE0001004UL)
#define DWT_CTRL_CYCCNTENA  (1UL << 0)

#define DWT_CTRL_REG        (*(volatile uint32_t *)DWT_CTRL_ADDR)
#define DWT_CYCCNT_REG      (*(volatile uint32_t *)DWT_CYCCNT_ADDR)

static void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   /* 使能跟踪单元，不开这个计数器不走 */
    DWT_CYCCNT_REG = 0;
    DWT_CTRL_REG  |= DWT_CTRL_CYCCNTENA;              /* 启动周期计数器 */
}

/* 文件名用 DHT11_ 前缀，避免和别的模块的 delay_us 撞名 */
static void DHT11_DelayUs(uint32_t us)
{
    uint32_t start  = DWT_CYCCNT_REG;
    uint32_t cycles = us * (SystemCoreClock / 1000000UL);   /* 72MHz → 1us = 72 个周期 */

    while ((uint32_t)(DWT_CYCCNT_REG - start) < cycles) { }
}

static void DHT11_DelayMs(uint32_t ms)
{
    while (ms--) {
        DHT11_DelayUs(1000);
    }
}

/* ----------------------------- 引脚电平 / 方向控制 ----------------------------- */
#define DHT11_DATA_READ()   GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

/** @brief 配置为开漏输出（主机驱动总线） */
static void DHT11_SetOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

/** @brief 配置为上拉输入（释放总线，由模块上拉电阻保持高电平） */
static void DHT11_SetInput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

/* ------------------------------- 内部读时序 ------------------------------- */

/**
 * @brief 读取一个数据位
 * @retval 0 / 1
 */
static uint8_t DHT11_ReadBit(void)
{
    uint32_t timeout;

    /* 等待 54us 左右的低电平结束 */
    timeout = 100;
    while (DHT11_DATA_READ() == Bit_RESET) {
        if (--timeout == 0) return 0;
        DHT11_DelayUs(1);
    }

    /* 高电平开始后等待 40us：
       位“0”高电平仅 23~27us，40us 时已变低；
       位“1”高电平 68~74us，40us 时仍为高 */
    DHT11_DelayUs(40);

    return (DHT11_DATA_READ() == Bit_SET) ? 1 : 0;
}

/**
 * @brief 读取一个字节（高位先出）
 */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i, byte = 0;
    for (i = 0; i < 8; i++) {
        byte <<= 1;
        if (DHT11_ReadBit()) byte |= 1;
    }
    return byte;
}

/* ------------------------------- 对外接口 ------------------------------- */

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_RCC, ENABLE);
    DWT_Init();
    DHT11_SetOutput();
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);   /* 总线空闲为高 */
}

uint8_t DHT11_Read(int8_t *temp, uint8_t *humi)
{
    uint8_t hum_h, hum_l, tmp_h, tmp_l, checksum;
    uint32_t timeout;

    /* 1. 主机发送起始信号：拉低 ≥18ms */
    DHT11_SetOutput();
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    DHT11_DelayMs(18);

    /* 2. 释放总线，切换为输入上拉 */
    DHT11_SetInput();
    DHT11_DelayUs(30);

    /* 3. 等待从机响应：先拉低约 83us，再拉高约 87us */
    timeout = 100;
    while (DHT11_DATA_READ() == Bit_SET) {
        if (--timeout == 0) return 1;                /* 无响应 */
        DHT11_DelayUs(1);
    }
    timeout = 100;
    while (DHT11_DATA_READ() == Bit_RESET) {
        if (--timeout == 0) return 1;
        DHT11_DelayUs(1);
    }
    timeout = 100;
    while (DHT11_DATA_READ() == Bit_SET) {
        if (--timeout == 0) return 1;
        DHT11_DelayUs(1);
    }

    /* 4. 连续读取 40bit 数据 */
    hum_h = DHT11_ReadByte();
    hum_l = DHT11_ReadByte();
    tmp_h = DHT11_ReadByte();
    tmp_l = DHT11_ReadByte();
    checksum = DHT11_ReadByte();

    /* 5. 校验：前四字节之和的低 8 位 = 校验字节 */
    if ((uint8_t)(hum_h + hum_l + tmp_h + tmp_l) != checksum) {
        return 2;
    }

    /* 6. 解析：温度低字节 Bit7 为符号位，1 表示负温度 */
    *humi = hum_h;
    if (tmp_l & 0x80) {
        *temp = -(int8_t)tmp_h;
    } else {
        *temp = (int8_t)tmp_h;
    }

    DHT11_SetOutput();
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);   /* 恢复空闲高电平 */
    return 0;
}
