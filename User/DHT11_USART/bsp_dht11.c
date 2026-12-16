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
 ******************************************************************************
 */
#include "bsp_dht11.h"

/* ------------------------- DWT 微秒级延时（自包含） ------------------------- */
static void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   /* 使能跟踪单元 */
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;              /* 启动周期计数器 */
}

static void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);
    while ((uint32_t)(DWT->CYCCNT - start) < ticks) { }
}

void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_us(1000);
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
        delay_us(1);
    }

    /* 高电平开始后等待 40us：
       位“0”高电平仅 23~27us，40us 时已变低；
       位“1”高电平 68~74us，40us 时仍为高 */
    delay_us(40);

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
    delay_ms(18);

    /* 2. 释放总线，切换为输入上拉 */
    DHT11_SetInput();
    delay_us(30);

    /* 3. 等待从机响应：先拉低约 83us，再拉高约 87us */
    timeout = 100;
    while (DHT11_DATA_READ() == Bit_SET) {
        if (--timeout == 0) return 1;                /* 无响应 */
        delay_us(1);
    }
    timeout = 100;
    while (DHT11_DATA_READ() == Bit_RESET) {
        if (--timeout == 0) return 1;
        delay_us(1);
    }
    timeout = 100;
    while (DHT11_DATA_READ() == Bit_SET) {
        if (--timeout == 0) return 1;
        delay_us(1);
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
