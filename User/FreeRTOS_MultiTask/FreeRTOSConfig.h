/**
  ******************************************************************************
  * @file    FreeRTOSConfig.h
  * @brief   FreeRTOS 内核裁剪配置（STM32F103ZE / Cortex-M3 / Keil AC5 / 72MHz）
  *
  *          这份文件决定"内核有多大、能开哪些功能、中断优先级怎么划"，
  *          是全工程唯一需要按芯片改的文件，内核源码一行都不用动。
  ******************************************************************************
  */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* 用 stm32f10x.h 只是为了拿到 SystemCoreClock 和 __NVIC_PRIO_BITS */
#include "stm32f10x.h"

/* ========================= 1. 调度器基本行为 ========================= */
#define configUSE_PREEMPTION                     1   /* 抢占式调度：高优先级就绪立刻抢占 */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  1   /* 用前导零指令选下一个任务，比通用算法快 */
#define configUSE_TICKLESS_IDLE                  0   /* 低功耗空闲：本例用不到 */
#define configCPU_CLOCK_HZ                       (SystemCoreClock)  /* 72MHz */
#define configTICK_RATE_HZ                       ((TickType_t)1000) /* 1ms 一个节拍 */
#define configMAX_PRIORITIES                     (7)  /* 可选优先级 0~6，数字越大越优先 */
#define configMINIMAL_STACK_SIZE                 ((uint16_t)128)     /* 空闲任务栈，单位是字(word) */
#define configMAX_TASK_NAME_LEN                  (16)
#define configUSE_16_BIT_TICKS                   0    /* 32 位节拍计数，49 天回绕一次 */
#define configIDLE_SHOULD_YIELD                  1    /* 空闲任务给同优先级的用户任务让路 */

/* ========================= 2. 同步组件开关 ========================= */
#define configUSE_MUTEXES                        1
#define configUSE_RECURSIVE_MUTEXES              1
#define configUSE_COUNTING_SEMAPHORES            1
#define configUSE_TASK_NOTIFICATIONS             1
#define configQUEUE_REGISTRY_SIZE                8    /* 调试时能在 IDE 里看到队列名字 */

/* ========================= 3. 内存管理 ========================= */
#define configSUPPORT_STATIC_ALLOCATION          0
#define configSUPPORT_DYNAMIC_ALLOCATION         1
#define configTOTAL_HEAP_SIZE                    ((size_t)(12 * 1024)) /* heap_4 管理的堆，单位字节 */
#define configAPPLICATION_ALLOCATED_HEAP         0

/* ========================= 4. 钩子函数 ========================= */
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0
#define configCHECK_FOR_STACK_OVERFLOW           2    /* 栈溢出检查（方法 2：填水印 + 越界双检） */
#define configUSE_MALLOC_FAILED_HOOK             1    /* 堆不够时进钩子，别让它静默死掉 */

/* ========================= 5. 运行时统计 ========================= */
#define configGENERATE_RUN_TIME_STATS            0
#define configUSE_TRACE_FACILITY                 0
#define configUSE_STATS_FORMATTING_FUNCTIONS     0

/* ========================= 6. 协程 / 软件定时器 ========================= */
#define configUSE_CO_ROUTINES                    0
#define configUSE_TIMERS                         0    /* 本例只用任务，不启用软件定时器 */

/* =================== 7. 中断优先级（Cortex-M3，4 位优先级） =================== */
/* STM32F103 只有 4 位优先级，取值 0~15，数字越小越紧急 */
#define configPRIO_BITS                          4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY          15  /* 内核（PendSV/SysTick）用最低 */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY     5   /* 能调 FreeRTOS API 的中断，优先级必须 ≥5 */

/* 内核实际写进寄存器的值：优先级要左移到高 4 位 */
#define configKERNEL_INTERRUPT_PRIORITY \
        (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
        (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* ========================= 8. 可选 API 裁剪 ========================= */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_xTaskGetIdleTaskHandle          1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_xTaskGetHandle                  1

/* ========================= 9. 断言 ========================= */
/* 调试期一定要留：参数写错、中断里调了普通 API，都会停在这里，比莫名跑飞好查 */
extern void vAssertCalled(const char *file, int line);
#define configASSERT(x)  if ((x) == 0) { vAssertCalled(__FILE__, __LINE__); }

/* ========================= 10. 异常向量映射 ========================= */
/* 内核的中断入口叫 vPortSVCHandler 等，这里把它们"改名"成启动文件里的向量名，
   这样启动文件的向量表就能直接跳到内核代码，不用改启动文件 */
#define vPortSVCHandler        SVC_Handler
#define xPortPendSVHandler     PendSV_Handler
#define xPortSysTickHandler    SysTick_Handler

#endif /* FREERTOS_CONFIG_H */
