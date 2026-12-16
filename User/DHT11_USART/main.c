/**
 ******************************************************************************
 * @file    main.c
 * @brief   DHT11 温湿度采集 -> USART1 -> PC 串口显示
 *
 * 串口参数：115200, 8 数据位, 无校验, 1 停止位
 * 采样周期：每 2 秒读取一次（说明书规定最小采样间隔 2s）
 * 串口输出格式：Temp:29C Humi:16%
 ******************************************************************************
 */
#include "stm32f10x.h"
#include "bsp_dht11.h"
#include "bsp_usart.h"
#include <stdio.h>

int main(void)
{
    int8_t  temperature = 0;
    uint8_t humidity     = 0;
    uint8_t res;

    USART1_Init(115200);
    DHT11_Init();

    /* DHT11 上电后需等待至少 2s 进入稳定状态 */
    delay_ms(2000);

    printf("==== DHT11 -> USART1 -> PC ====\r\n");
    printf("Baud 115200 8-N-1. Sampling DHT11 every 2 seconds.\r\n");

    while (1) {
        res = DHT11_Read(&temperature, &humidity);

        if (res == 0) {
            printf("Temp:%dC Humi:%d%%\r\n", temperature, humidity);
        } else if (res == 1) {
            printf("DHT11 no response, check wiring.\r\n");
        } else {
            printf("DHT11 checksum error, discard data.\r\n");
        }

        delay_ms(2000);                 /* 采样间隔 ≥2s */
    }
}
