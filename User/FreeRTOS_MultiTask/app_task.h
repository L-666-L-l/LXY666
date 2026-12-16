/**
  ******************************************************************************
  * @file    app_task.h
  * @brief   应用层任务划分：优先级、栈大小、消息类型、共享状态
  *
  *          原来 main() 里 while(1) 挨个调用的功能，现在拆成 5 个独立任务：
  *            优先级 5  Task_DHT11  温湿度采集（位时序敏感，必须最高）
  *            优先级 4  Task_KEY    按键事件处理（要跟手）
  *            优先级 3  Task_CMD    串口命令解析
  *            优先级 2  Task_LED    花色显示 / 蜂鸣器输出（500ms 周期）
  *            优先级 1  Task_LOG    日志串口输出（独占 USART，最低优先级即可）
  ******************************************************************************
  */
#ifndef __APP_TASK_H
#define __APP_TASK_H

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* ============================ 任务优先级 ============================ */
/* 数字越大越优先；0 是空闲任务，用户任务从 1 开始 */
#define PRIO_DHT11          5
#define PRIO_KEY            4
#define PRIO_CMD            3
#define PRIO_LED            2
#define PRIO_LOG            1

/* ============================ 任务栈大小 ============================ */
/* 单位是字（1 字 = 4 字节）：128 字 = 512 字节，够普通任务用；
   用了 vsnprintf 的日志任务给多一点，否则容易栈溢出 */
#define STK_DHT11           160
#define STK_KEY             128
#define STK_CMD             160
#define STK_LED             128
#define STK_LOG             192

/* ============================ 时间参数 ============================ */
#define LED_STEP_MS         500     /* 换一种花色的间隔 */
#define DHT11_PERIOD_MS     2000    /* DHT11 采样间隔，说明书要求 ≥2s */
#define LOG_QUEUE_LEN       12      /* 日志队列深度 */

/* ============================ 消息类型 ============================ */
/* 日志消息：整块拷贝进队列，不传指针，避免"发完就被改写"的坑 */
#define LOG_TEXT_MAX        48
typedef struct
{
    char text[LOG_TEXT_MAX];
} LogMsg_t;

/* 按键编号 KEY_ID_K1 / KEY_ID_K2 已挪到 bsp_key.h（中断服务函数也要用） */

/* ============================ 共享状态 ============================ */
/* 多个任务都要读这些量，用 taskENTER_CRITICAL() 保护"读-改-写" */
typedef struct
{
    uint8_t display_on;     /* 1 = 花色显示中，0 = 全灭        */
    uint8_t beep_on;        /* 1 = 蜂鸣器响，  0 = 停           */
    uint8_t step;           /* 当前花色序号 0~6                */
    int8_t  temp;           /* 最近一次温度（℃）               */
    uint8_t humi;           /* 最近一次湿度（%RH）             */
    uint8_t dht_state;      /* 0 正常 / 1 无响应 / 2 校验失败   */
} SysState_t;

extern SysState_t    g_sys;         /* 全局状态，写操作一律进临界区 */
extern QueueHandle_t g_log_queue;   /* 日志队列，Task_LOG 独占消费  */

/* ============================ 对外接口 ============================ */
void App_Init(void);                        /* 建日志队列 + 恢复默认状态 */
void App_CreateTasks(void);                 /* 创建 5 个任务（还没开始调度） */
void App_Log(const char *fmt, ...);         /* 线程安全的格式化日志（内部进队列） */
uint8_t App_ToggleDisplay(void);            /* 显示 开/关 翻转，返回新状态 */
uint8_t App_ToggleBeep(void);               /* 蜂鸣器 响/停 翻转，返回新状态 */

#endif /* __APP_TASK_H */
