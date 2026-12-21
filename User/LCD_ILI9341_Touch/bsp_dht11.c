/**
  ******************************************************************************
  * @file    bsp_dht11.c
  * @brief   DHT11 driver, timing taken from the Aosong datasheet.
  *
  *          Host start signal : pull the bus low for 18 .. 30 ms, then release
  *          Sensor response   : 83 us low, then 87 us high
  *          One data bit      : 54 us low, then 23 .. 27 us high for a 0,
  *                              68 .. 74 us high for a 1
  *          Frame             : humidity high, humidity low, temperature high,
  *                              temperature low, checksum
  *          Sampling period   : at least 2 s between two conversions
  *
  *          The microsecond waits come from bsp_delay, which uses the DWT
  *          cycle counter, so the bit sampling is independent of the compiler
  *          optimisation level. Nothing may preempt this routine while it runs,
  *          a single stolen microsecond shifts every following bit.
  ******************************************************************************
  */
#include "bsp_dht11.h"
#include "bsp_delay.h"

#define DHT11_DATA_READ()   GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

/**
  * @brief  Drive the bus from the host side.
  */
static void DHT11_SetOutput(void)
{
    GPIO_InitTypeDef gpio;

    gpio.GPIO_Pin   = DHT11_GPIO_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &gpio);
}

/**
  * @brief  Release the bus, the module pull-up holds it high.
  */
static void DHT11_SetInput(void)
{
    GPIO_InitTypeDef gpio;

    gpio.GPIO_Pin   = DHT11_GPIO_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &gpio);
}

/**
  * @brief  Read one data bit.
  */
static uint8_t DHT11_ReadBit(void)
{
    uint32_t timeout = 100U;

    /* the 54 us low phase of the previous bit */
    while (DHT11_DATA_READ() == Bit_RESET)
    {
        if (timeout-- == 0U)
        {
            return 0U;
        }
        Delay_us(1);
    }

    /* sample 40 us into the high phase: a 0 is already low again at 27 us,
       a 1 is still high until 74 us */
    Delay_us(40);

    return (DHT11_DATA_READ() == Bit_SET) ? 1U : 0U;
}

/**
  * @brief  Read one byte, most significant bit first.
  */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i;
    uint8_t value = 0;

    for (i = 0; i < 8U; i++)
    {
        value = (uint8_t)(value << 1);
        if (DHT11_ReadBit() != 0U)
        {
            value = (uint8_t)(value | 1U);
        }
    }

    return value;
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_RCC, ENABLE);

    DHT11_SetOutput();
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);      /* idle high */
}

/**
  * @brief  One blocking conversion.
  */
uint8_t DHT11_Read(int8_t *temp, uint8_t *humi)
{
    uint8_t  hum_h;
    uint8_t  hum_l;
    uint8_t  tmp_h;
    uint8_t  tmp_l;
    uint8_t  checksum;
    uint32_t timeout;

    /* 1. start signal, low for 18 ms */
    DHT11_SetOutput();
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    Delay_us(18000U);

    /* 2. release the bus and let the sensor answer */
    DHT11_SetInput();
    Delay_us(30U);

    /* 3. response: it must go low, then high, then low again */
    timeout = 100U;
    while (DHT11_DATA_READ() == Bit_SET)
    {
        if (timeout-- == 0U)
        {
            return 1U;
        }
        Delay_us(1);
    }

    timeout = 100U;
    while (DHT11_DATA_READ() == Bit_RESET)
    {
        if (timeout-- == 0U)
        {
            return 1U;
        }
        Delay_us(1);
    }

    timeout = 100U;
    while (DHT11_DATA_READ() == Bit_SET)
    {
        if (timeout-- == 0U)
        {
            return 1U;
        }
        Delay_us(1);
    }

    /* 4. 40 data bits */
    hum_h    = DHT11_ReadByte();
    hum_l    = DHT11_ReadByte();
    tmp_h    = DHT11_ReadByte();
    tmp_l    = DHT11_ReadByte();
    checksum = DHT11_ReadByte();

    /* 5. the low byte of the four byte sum must equal the checksum */
    if ((uint8_t)(hum_h + hum_l + tmp_h + tmp_l) != checksum)
    {
        return 2U;
    }

    /* 6. bit7 of the temperature low byte carries the sign */
    *humi = hum_h;

    if ((tmp_l & 0x80U) != 0U)
    {
        *temp = (int8_t)(-(int8_t)tmp_h);
    }
    else
    {
        *temp = (int8_t)tmp_h;
    }

    DHT11_SetOutput();
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);

    return 0U;
}
