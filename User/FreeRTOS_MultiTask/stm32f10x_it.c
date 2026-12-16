/**
  ******************************************************************************
  * @file    stm32f10x_it.c
  * @brief   异常处理（FreeRTOS 专用裁剪版）
  *
  *          ★ 和裸机版最大的不同：这里只留"出错才进来"的几个异常，
  *            SysTick / SVC / PendSV 三个必须空着，全部交给 FreeRTOS 内核：
  *
  *              SysTick_Handler  ← xPortSysTickHandler   系统节拍
  *              SVC_Handler      ← vPortSVCHandler       启动第一个任务
  *              PendSV_Handler   ← xPortPendSVHandler    任务切换
  *
  *            这三个函数名在 FreeRTOSConfig.h 第 10 节被"改名"映射到内核实现，
  *            所以本文件里绝对不能再定义它们，否则链接时报 Symbol Multiply Defined。
  *
  *          同理，USART1_IRQHandler 在 bsp_usart.c、EXTI0/EXTI15_10_IRQHandler
  *          在 bsp_key.c 里，也不能在这里重复定义。
  ******************************************************************************
  */
#include "stm32f10x_it.h"

void NMI_Handler(void)
{
    for (;;)
    {
    }
}

/**
  * @brief  硬件错误：最常见的原因是栈溢出、访问非法地址、中断优先级配错。
  * @note   调试时在这里打断点，看 Call Stack 就能定位到出错的函数。
  */
void HardFault_Handler(void)
{
    for (;;)
    {
    }
}

void MemManage_Handler(void)
{
    for (;;)
    {
    }
}

void BusFault_Handler(void)
{
    for (;;)
    {
    }
}

void UsageFault_Handler(void)
{
    for (;;)
    {
    }
}

void DebugMon_Handler(void)
{
}
