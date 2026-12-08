#include "beep.h"
#include "delay.h"

/* ==================== 硬件定义 ==================== */
#define BEEP_PORT               GPIOA
#define BEEP_PIN                GPIO_Pin_8
#define BEEP_CLK                RCC_APB2Periph_GPIOA

/* 1 = 高电平响（本板），0 = 低电平响 */
#define BEEP_ACTIVE_LEVEL       1

/* ==================== 状态定义 ==================== */
typedef enum
{
    BEEP_STATE_OFF = 0,     /* 静音阶段 */
    BEEP_STATE_ON           /* 鸣叫阶段 */
} BeepState_t;

/* ==================== 内部变量 ==================== */
static BeepState_t s_state   = BEEP_STATE_OFF;   /* 当前状态 */
static uint32_t    s_tick    = 0;                /* 进入当前状态的时刻 */
static uint32_t    s_on_ms   = BEEP_ON_MS_DEFAULT;   /* 响的时长 */
static uint32_t    s_off_ms  = BEEP_OFF_MS_DEFAULT;  /* 停的时长 */
static uint8_t     s_running = 0;                /* 1 = 正在交替鸣叫 */

/* ==================== IO 操作 ==================== */
void Beep_On(void)
{
#if (BEEP_ACTIVE_LEVEL == 1)
    GPIO_SetBits(BEEP_PORT, BEEP_PIN);
#else
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
#endif
}

void Beep_Off(void)
{
#if (BEEP_ACTIVE_LEVEL == 1)
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
#else
    GPIO_SetBits(BEEP_PORT, BEEP_PIN);
#endif
}

/* ==================== 初始化 ==================== */
void Beep_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    Beep_Off();                       /* 上电先静音 */

    s_state   = BEEP_STATE_OFF;
    s_tick    = Delay_GetTick();
    s_running = 0;
}

/* ==================== 参数设置 ==================== */
void Beep_SetTime(uint32_t on_ms, uint32_t off_ms)
{
    s_on_ms  = on_ms;
    s_off_ms = off_ms;
}

/* ==================== 启停控制 ==================== */
void Beep_Start(void)
{
    s_state   = BEEP_STATE_OFF;       /* 先静音，安静 s_off_ms 后再响 */
    s_tick    = Delay_GetTick();
    s_running = 1;
}

void Beep_Stop(void)
{
    s_running = 0;
    s_state   = BEEP_STATE_OFF;
    Beep_Off();
}

/* ==================== 状态机核心 ==================== */
/*
 * 每个状态只做两件事：
 *   1. 看看在这个状态里呆够时间没有（Delay_Elapsed 非阻塞判断）
 *   2. 呆够了就切到下一个状态，并记录切换时刻
 * 整个过程不阻塞 CPU，主循环里还能跑别的任务
 */
void Beep_Task(void)
{
    if (s_running == 0)
    {
        return;
    }

    switch (s_state)
    {
    case BEEP_STATE_OFF:                       /* 静音中 */
        if (Delay_Elapsed(s_tick, s_off_ms))   /* 停够 s_off_ms 了？ */
        {
            Beep_On();                         /* 开始响 */
            s_state = BEEP_STATE_ON;
            s_tick  = Delay_GetTick();         /* 重新计时 */
        }
        break;

    case BEEP_STATE_ON:                        /* 鸣叫中 */
        if (Delay_Elapsed(s_tick, s_on_ms))    /* 响够 s_on_ms 了？ */
        {
            Beep_Off();                        /* 停止响 */
            s_state = BEEP_STATE_OFF;
            s_tick  = Delay_GetTick();         /* 重新计时 */
        }
        break;

    default:
        s_state = BEEP_STATE_OFF;
        s_tick  = Delay_GetTick();
        break;
    }
}