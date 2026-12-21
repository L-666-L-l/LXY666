/**
  ******************************************************************************
  * @file    bsp_i2c_soft.c
  * @brief   Bit-banged I2C master on PB6 (SCL) and PB7 (SDA).
  *
  *          Why software I2C instead of the STM32 hardware peripheral:
  *            - PB6/PB7 are wired on the board header JP5 pins 1 and 2 and
  *              already carry 4k7 pull-ups to 3V3 (shared with the AT24C02),
  *              so both pins are open drain with the right level;
  *            - the F103 hardware I2C is known to jam its BUSY flag when a
  *              transfer is aborted mid byte, which needs a recovery routine
  *              that is hard to explain in a report;
  *            - the module runs at about 150 kHz here, far more than the
  *              400 kHz ceiling needed by an MPU6050, which tops out at
  *              400 kHz.
  *
  *          Both lines are configured GPIO_Mode_Out_OD, so writing 1 releases
  *          the line and the external resistor pulls it up.
  ******************************************************************************
  */
#include "bsp_i2c_soft.h"
#include "bsp_delay.h"

/* ------------------------------- pin macros -------------------------------- */
#define SCL_HIGH()      (I2C_SCL_PORT->BSRR = I2C_SCL_PIN)
#define SCL_LOW()       (I2C_SCL_PORT->BRR  = I2C_SCL_PIN)
#define SDA_HIGH()      (I2C_SDA_PORT->BSRR = I2C_SDA_PIN)
#define SDA_LOW()       (I2C_SDA_PORT->BRR  = I2C_SDA_PIN)

#define SCL_READ()      (((I2C_SCL_PORT->IDR & I2C_SCL_PIN) != 0U) ? 1U : 0U)
#define SDA_READ()      (((I2C_SDA_PORT->IDR & I2C_SDA_PIN) != 0U) ? 1U : 0U)

/* ------------------------------ timing ------------------------------------- */
#define I2C_DELAY_US    3U      /* 3 us per half period, about 150 kHz       */
#define I2C_STRETCH_MS  5U      /* give up on a stuck SCL after 5 ms         */

/* --------------------------- low level helpers ----------------------------- */
static void I2C_Delay(void)
{
    Delay_us(I2C_DELAY_US);
}

/**
  * @brief  Wait until the slave releases SCL (clock stretching).
  * @retval 1 = line high, 0 = timeout
  */
static uint8_t I2C_WaitSclHigh(void)
{
    uint32_t start = GetTick();

    while (SCL_READ() == 0U)
    {
        if ((GetTick() - start) > I2C_STRETCH_MS)
        {
            return 0U;
        }
    }

    return 1U;
}

/**
  * @brief  START: SDA falls while SCL is high.
  */
static void I2C_Start(void)
{
    SDA_HIGH();
    SCL_HIGH();
    I2C_Delay();
    SDA_LOW();
    I2C_Delay();
    SCL_LOW();
    I2C_Delay();
}

/**
  * @brief  STOP: SDA rises while SCL is high.
  */
static void I2C_Stop(void)
{
    SDA_LOW();
    I2C_Delay();
    SCL_HIGH();
    I2C_Delay();
    SDA_HIGH();
    I2C_Delay();
}

/**
  * @brief  Send one bit, MSB first.
  */
static void I2C_WriteBit(uint8_t bit)
{
    if (bit != 0U)
    {
        SDA_HIGH();
    }
    else
    {
        SDA_LOW();
    }
    I2C_Delay();
    SCL_HIGH();
    (void)I2C_WaitSclHigh();
    I2C_Delay();
    SCL_LOW();
    I2C_Delay();
}

/**
  * @brief  Sampling SDA happens while SCL is high.
  */
static uint8_t I2C_ReadBit(void)
{
    uint8_t bit;

    SDA_HIGH();
    I2C_Delay();
    SCL_HIGH();
    (void)I2C_WaitSclHigh();
    I2C_Delay();
    bit = SDA_READ();
    SCL_LOW();
    I2C_Delay();

    return bit;
}

/**
  * @brief  Send 8 bits and collect the ACK.
  * @retval 0 = acknowledged, 1 = not acknowledged
  */
static uint8_t I2C_WriteByte(uint8_t value)
{
    uint8_t i;
    uint8_t nack;

    for (i = 0; i < 8U; i++)
    {
        I2C_WriteBit((uint8_t)((value & 0x80U) != 0U));
        value = (uint8_t)(value << 1);
    }

    nack = I2C_ReadBit();   /* slave pulls SDA low for ACK */

    return nack;
}

/**
  * @brief  Read 8 bits and drive the ACK of the master.
  * @param  ack 0 = master acknowledges (more bytes wanted), 1 = NACK
  */
static uint8_t I2C_ReadByte(uint8_t ack)
{
    uint8_t i;
    uint8_t value = 0U;

    for (i = 0; i < 8U; i++)
    {
        value = (uint8_t)(value << 1);
        value |= I2C_ReadBit();
    }

    I2C_WriteBit(ack);

    return value;
}

/* ------------------------------- public API -------------------------------- */
/**
  * @brief  Configure PB6/PB7 as open drain and release both lines.
  */
void SoftI2C_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(I2C_GPIO_CLK, ENABLE);

    gpio.GPIO_Pin   = I2C_SCL_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_SCL_PORT, &gpio);

    gpio.GPIO_Pin   = I2C_SDA_PIN;
    GPIO_Init(I2C_SDA_PORT, &gpio);

    SDA_HIGH();
    SCL_HIGH();
    Delay_us(10);

    /* nine clocks release a slave that was left mid byte by a previous reset */
    {
        uint8_t i;

        for (i = 0; i < 9U; i++)
        {
            SCL_LOW();
            I2C_Delay();
            SCL_HIGH();
            I2C_Delay();
        }
    }
    I2C_Stop();
}

/**
  * @brief  Write a register then a block of bytes.
  * @retval 0 on success
  */
uint8_t SoftI2C_WriteBytes(uint8_t addr7, uint8_t reg,
                           const uint8_t *buf, uint8_t len)
{
    uint8_t i;

    I2C_Start();
    if (I2C_WriteByte((uint8_t)(addr7 << 1)) != 0U)
    {
        I2C_Stop();
        return 1U;
    }
    if (I2C_WriteByte(reg) != 0U)
    {
        I2C_Stop();
        return 2U;
    }

    for (i = 0; i < len; i++)
    {
        if (I2C_WriteByte(buf[i]) != 0U)
        {
            I2C_Stop();
            return 3U;
        }
    }

    I2C_Stop();

    return 0U;
}

/**
  * @brief  Point at a register and read a block back.
  * @retval 0 on success
  */
uint8_t SoftI2C_ReadBytes(uint8_t addr7, uint8_t reg,
                          uint8_t *buf, uint8_t len)
{
    uint8_t i;

    if (len == 0U)
    {
        return 0U;
    }

    I2C_Start();
    if (I2C_WriteByte((uint8_t)(addr7 << 1)) != 0U)
    {
        I2C_Stop();
        return 1U;
    }
    if (I2C_WriteByte(reg) != 0U)
    {
        I2C_Stop();
        return 2U;
    }

    /* repeated START switches the direction without giving up the bus */
    I2C_Start();
    if (I2C_WriteByte((uint8_t)((addr7 << 1) | 0x01U)) != 0U)
    {
        I2C_Stop();
        return 3U;
    }

    for (i = 0; i < len; i++)
    {
        /* every byte but the last is acknowledged */
        buf[i] = I2C_ReadByte((uint8_t)((i == (uint8_t)(len - 1U)) ? 1U : 0U));
    }

    I2C_Stop();

    return 0U;
}

/**
  * @brief  Check whether a device answers at 7 bit address addr7.
  * @retval 0 = present
  */
uint8_t SoftI2C_Probe(uint8_t addr7)
{
    uint8_t nack;

    I2C_Start();
    nack = I2C_WriteByte((uint8_t)(addr7 << 1));
    I2C_Stop();

    return nack;
}
