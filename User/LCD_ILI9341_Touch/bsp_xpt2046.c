/**
  ******************************************************************************
  * @file    bsp_xpt2046.c
  * @brief   XPT2046 driver, software SPI, 12 bit differential conversions.
  *
  *          Frame layout for one conversion:
  *            1. CS# low
  *            2. eight command bits, MSB first, the chip latches DIN on the
  *               rising edge of DCLK
  *            3. the conversion itself takes up to 6 us, DOUT stays low while
  *               the chip is busy, so the wait cannot be skipped
  *            4. one dummy clock clears the busy phase
  *            5. twelve data bits, MSB first, DOUT is updated on the falling
  *               edge and sampled while DCLK is low
  *            6. CS# high
  *
  *          Skipping step 3 is the classic mistake: the first bits then read
  *          the busy level instead of the conversion result, the whole value
  *          is shifted and the touch position looks wildly wrong.
  ******************************************************************************
  */
#include "bsp_xpt2046.h"
#include "bsp_delay.h"

/* ------------------------------ pin helpers ------------------------------ */
#define TP_CS_LOW()     (GPIOD->BRR  = GPIO_Pin_13)
#define TP_CS_HIGH()    (GPIOD->BSRR = GPIO_Pin_13)

#define TP_CLK_LOW()    (GPIOE->BRR  = GPIO_Pin_0)
#define TP_CLK_HIGH()   (GPIOE->BSRR = GPIO_Pin_0)

#define TP_DIN_LOW()    (GPIOE->BRR  = GPIO_Pin_2)
#define TP_DIN_HIGH()   (GPIOE->BSRR = GPIO_Pin_2)

#define TP_DOUT_READ()  (((GPIOE->IDR & GPIO_Pin_3) != 0U) ? 1U : 0U)
#define TP_IRQ_READ()   (((GPIOE->IDR & GPIO_Pin_4) == 0U) ? 1U : 0U)

/* one bit period is about 3 us, far below the 2 MHz SPI limit */
#define TP_BIT_DELAY_US 1U

/**
  * @brief  Configure the touch pins: three outputs, two inputs with pull-up.
  */
void TP_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE, ENABLE);

    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;

    /* CS# on port D */
    gpio.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOD, &gpio);

    /* DCLK and DIN on port E */
    gpio.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_2;
    GPIO_Init(GPIOE, &gpio);

    /* DOUT and PENIRQ: inputs, the pull-up keeps PENIRQ high when released */
    gpio.GPIO_Mode = GPIO_Mode_IPU;

    gpio.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4;
    GPIO_Init(GPIOE, &gpio);

    TP_CS_HIGH();
    TP_CLK_LOW();
    TP_DIN_LOW();

    Delay_ms(10);   /* let the controller finish its own power up */
}

/* ---------------------------- bit-bang transfer -------------------------- */
/**
  * @brief  Run one conversion and return its 12 bit result.
  * @param  cmd : control byte, XPT2046_CMD_X or XPT2046_CMD_Y
  * @retval 0 .. 4095
  */
static uint16_t TP_Transfer(uint8_t cmd)
{
    uint16_t data = 0;
    uint8_t  i;
    uint8_t  bit;

    TP_CS_LOW();
    TP_CLK_LOW();
    Delay_us(TP_BIT_DELAY_US);

    /* command phase: MSB first, latched by the chip on the rising edge */
    for (i = 0; i < 8U; i++)
    {
        TP_CLK_LOW();

        if ((cmd & 0x80U) != 0U)
        {
            TP_DIN_HIGH();
        }
        else
        {
            TP_DIN_LOW();
        }

        cmd = (uint8_t)(cmd << 1);
        Delay_us(TP_BIT_DELAY_US);

        TP_CLK_HIGH();
        Delay_us(TP_BIT_DELAY_US);
    }

    TP_CLK_LOW();

    /* conversion: the chip holds DOUT low for up to 6 us while it converts */
    Delay_us(6);

    /* one dummy clock leaves the busy phase behind */
    TP_CLK_HIGH();
    Delay_us(TP_BIT_DELAY_US);
    TP_CLK_LOW();
    Delay_us(TP_BIT_DELAY_US);

    /* data phase: MSB first, DOUT is stable while DCLK is low */
    for (i = 0; i < 12U; i++)
    {
        bit = TP_DOUT_READ();

        data = (uint16_t)(data << 1);
        data = (uint16_t)(data | bit);

        Delay_us(TP_BIT_DELAY_US);
        TP_CLK_HIGH();
        Delay_us(TP_BIT_DELAY_US);
        TP_CLK_LOW();
    }

    TP_CS_HIGH();
    Delay_us(TP_BIT_DELAY_US);

    return (uint16_t)(data & 0x0FFFU);
}

/**
  * @brief  Take five samples of one channel and return the median.
  *
  *         The median rejects the single outlier samples produced by contact
  *         bounce right after the pen lands, which a plain average would smear
  *         into the result.
  */
static uint16_t TP_ReadChannel(uint8_t cmd)
{
    uint16_t v[5];
    uint16_t tmp;
    uint8_t  i;
    uint8_t  j;

    for (i = 0; i < 5U; i++)
    {
        v[i] = TP_Transfer(cmd);
    }

    /* insertion sort of the five samples */
    for (i = 1; i < 5U; i++)
    {
        tmp = v[i];
        j   = i;

        while ((j > 0U) && (v[j - 1U] > tmp))
        {
            v[j] = v[j - 1U];
            j--;
        }

        v[j] = tmp;
    }

    return v[2];
}

/* ------------------------------- public API ------------------------------ */
uint16_t TP_ReadX(void)
{
    return TP_ReadChannel(XPT2046_CMD_X);
}

uint16_t TP_ReadY(void)
{
    return TP_ReadChannel(XPT2046_CMD_Y);
}

uint8_t TP_IsPressed(void)
{
    return TP_IRQ_READ();
}

/**
  * @brief  Read one coordinate pair, guarded by the PENIRQ line.
  */
uint8_t TP_GetRaw(uint16_t *x, uint16_t *y)
{
    uint16_t raw_x;
    uint16_t raw_y;

    if (TP_IsPressed() == 0U)
    {
        return 0U;
    }

    raw_x = TP_ReadX();
    raw_y = TP_ReadY();

    /* the pen may have been lifted between the two conversions */
    if (TP_IsPressed() == 0U)
    {
        return 0U;
    }

    *x = raw_x;
    *y = raw_y;

    return 1U;
}
