/**
  ******************************************************************************
  * @file    bsp_mpu6050.c
  * @brief   MPU6050 six axis driver on top of the bit-banged I2C bus.
  *
  *          Wiring (module pins -> board header JP5):
  *              VCC -> 3V3   (the module also accepts 5V, keep 3V3 so SDA
  *                            never exceeds the STM32 input limit)
  *              GND -> GND
  *              SCL -> PB6   (JP5 pin 1)
  *              SDA -> PB7   (JP5 pin 2)
  *              INT -> not used, the driver polls
  *
  *          AD0 is tied low on the usual breakout, so the address is 0x68.
  *          Only the accelerometer is used: a pedometer needs the vertical
  *          impact, the gyroscope would only add drift.
  ******************************************************************************
  */
#include "bsp_mpu6050.h"
#include "bsp_i2c_soft.h"
#include "bsp_delay.h"

/* ------------------------------ registers --------------------------------- */
#define MPU_REG_SMPLRT_DIV      0x19U
#define MPU_REG_CONFIG          0x1AU
#define MPU_REG_GYRO_CONFIG     0x1BU
#define MPU_REG_ACCEL_CONFIG    0x1CU
#define MPU_REG_ACCEL_XOUT_H    0x3BU
#define MPU_REG_PWR_MGMT_1      0x6BU
#define MPU_REG_WHO_AM_I        0x75U

#define MPU_ADDR                0x68U
#define MPU_WHO_AM_I_VALUE      0x68U

/**
  * @brief  Write one register.
  */
static uint8_t MPU_WriteReg(uint8_t reg, uint8_t value)
{
    return SoftI2C_WriteBytes(MPU_ADDR, reg, &value, 1U);
}

/**
  * @brief  Read one register.
  */
static uint8_t MPU_ReadReg(uint8_t reg, uint8_t *value)
{
    return SoftI2C_ReadBytes(MPU_ADDR, reg, value, 1U);
}

/**
  * @brief  Wake the chip up and configure it for a 50 Hz pedometer loop.
  * @retval 0 = ready, 1 = no answer on the bus, 2 = wrong device id
  */
uint8_t MPU6050_Init(void)
{
    uint8_t id = 0U;

    SoftI2C_Init();

    if (SoftI2C_Probe(MPU_ADDR) != 0U)
    {
        return 1U;
    }

    /* WHO_AM_I tells an MPU6050 from an MPU6500 clone sitting on the same bus */
    if ((MPU_ReadReg(MPU_REG_WHO_AM_I, &id) != 0U) || (id != MPU_WHO_AM_I_VALUE))
    {
        return 2U;
    }

    /* full reset, then wait for the internal registers to come back */
    (void)MPU_WriteReg(MPU_REG_PWR_MGMT_1, 0x80U);
    Delay_ms(120U);

    /* wake up, clock source = internal 8 MHz oscillator.  Using the X axis
       gyro PLL here would need the gyro running, which this project does not
       use, and would add a start up delay for nothing. */
    (void)MPU_WriteReg(MPU_REG_PWR_MGMT_1, 0x01U);
    Delay_ms(20U);

    (void)MPU_WriteReg(MPU_REG_SMPLRT_DIV, 19U);   /* 1000/(1+19) = 50 Hz   */
    (void)MPU_WriteReg(MPU_REG_CONFIG, 0x03U);     /* DLPF 44 Hz on accel   */
    (void)MPU_WriteReg(MPU_REG_GYRO_CONFIG, 0x00U);
    (void)MPU_WriteReg(MPU_REG_ACCEL_CONFIG, 0x00U);  /* +-2 g, 16384 LSB/g */

    return 0U;
}

/**
  * @brief  Read the three accelerometer axes in one burst.
  * @param  raw  six raw bytes, big endian pairs
  * @retval 0 on success
  */
uint8_t MPU6050_ReadAccelRaw(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];

    if (SoftI2C_ReadBytes(MPU_ADDR, MPU_REG_ACCEL_XOUT_H, buf, 6U) != 0U)
    {
        return 1U;
    }

    *ax = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    *ay = (int16_t)(((uint16_t)buf[2] << 8) | buf[3]);
    *az = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);

    return 0U;
}

/**
  * @brief  Who am I, for the start up banner.
  */
uint8_t MPU6050_WhoAmI(void)
{
    uint8_t id = 0U;

    (void)MPU_ReadReg(MPU_REG_WHO_AM_I, &id);

    return id;
}
