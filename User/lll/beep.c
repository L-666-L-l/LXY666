#include "beep.h"
#include "delay.h"

/* ==================== 硬件定义 ==================== */
#define BEEP_PORT               GPIOA
#define BEEP_PIN                GPIO_Pin_8
#define BEEP_CLK                RCC_APB2Periph_GPIOA

/* 1 = 高电平响（本板），0 = 低电平响 */
#define BEEP_ACTIVE_LEVEL       1

/* ==================== 节奏表 ==================== */
/*
 * 统一用"表 + 单位时长"的方式驱动，表里按 响/停 交替排列：
 *   偶数下标(0,2,4...) = 响   奇数下标(1,3,5...) = 停
 * 数值的单位是 u（1u = s_unit_ms 毫秒），最后一项必须是"停"，
 * 这样走完回到表头时正好接上下一个"响"。
 */

/*
 * SOS 表：S(···) O(---) S(···)
 *   · 的时长 = 1u，- 的时长 = 3u
 *   点/划之间停 1u，字母之间停 3u，两组 SOS 之间停 7u
 */
static const uint16_t s_sos_pattern[] =
{
    /* --- S : 三短 --- */
    1, 1,               /* ·  停顿 1u          */
    1, 1,               /* ·  停顿 1u          */
    1, 3,               /* ·  停顿 3u（字母间隔） */
    /* --- O : 三长 --- */
    3, 1,               /* -  停顿 1u          */
    3, 1,               /* -  停顿 1u          */
    3, 3,               /* -  停顿 3u（字母间隔） */
    /* --- S : 三短 --- */
    1, 1,               /* ·  停顿 1u          */
    1, 1,               /* ·  停顿 1u          */
    1, 7                /* ·  停顿 7u（词组间隔，之后重新开始） */
};

#define SOS_PATTERN_LEN     (sizeof(s_sos_pattern) / sizeof(s_sos_pattern[0]))

/* "响-停交替"模式的表，运行时由 Beep_SetTime() 填充，单位固定 1ms */
static uint16_t s_alt_pattern[2] =
{
    BEEP_ON_MS_DEFAULT,
    BEEP_OFF_MS_DEFAULT
};

/* ==================== 内部变量 ==================== */
static const uint16_t *s_pattern  = s_alt_pattern;   /* 当前使用的节奏表 */
static uint8_t         s_pat_len  = 2;               /* 表长 */
static uint8_t         s_pat_idx  = 0;               /* 当前走到第几项 */
static uint16_t        s_unit_ms  = 1;               /* 1u = 多少 ms */
static uint32_t        s_tick     = 0;               /* 本项开始的时刻 */
static uint8_t         s_running  = 0;               /* 1 = 正在播节奏 */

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

/* 按"响 / 停"刷新 IO */
static void Beep_Apply(uint8_t on)
{
    if (on)
    {
        Beep_On();
    }
    else
    {
        Beep_Off();
    }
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

    s_pattern = s_alt_pattern;
    s_pat_len = 2;
    s_pat_idx = 0;
    s_unit_ms = 1;
    s_tick    = Delay_GetTick();
    s_running = 0;
}

/* ==================== 参数设置 ==================== */
void Beep_SetTime(uint32_t on_ms, uint32_t off_ms)
{
    /* 表项是 16 位，超范围就截到最大，避免溢出 */
    s_alt_pattern[0] = (on_ms  > 0xFFFF) ? 0xFFFF : (uint16_t)on_ms;
    s_alt_pattern[1] = (off_ms > 0xFFFF) ? 0xFFFF : (uint16_t)off_ms;
}

/* ==================== 启停控制 ==================== */
void Beep_Start(void)
{
    s_pattern = s_alt_pattern;
    s_pat_len = 2;
    s_unit_ms = 1;                    /* 交替模式单位就是 1ms */
    s_pat_idx = 1;                    /* 从"停"开始，先安静 off_ms */
    s_tick    = Delay_GetTick();
    s_running = 1;

    Beep_Apply(0);
}

void Beep_SosStart(uint16_t unit_ms)
{
    if (unit_ms == 0)
    {
        unit_ms = BEEP_SOS_UNIT_MS_DEFAULT;
    }

    s_pattern = s_sos_pattern;
    s_pat_len = (uint8_t)SOS_PATTERN_LEN;
    s_unit_ms = unit_ms;
    s_pat_idx = 0;                    /* 从第一个短音开始 */
    s_tick    = Delay_GetTick();
    s_running = 1;

    Beep_Apply(1);                    /* 立即发出"·" */
}

void Beep_Stop(void)
{
    s_running = 0;
    s_pat_idx = 0;
    Beep_Off();
}

/* ==================== 状态机核心 ==================== */
/*
 * 每一步只做两件事：
 *   1. 判断当前这一项（响或停）时间到没到
 *   2. 到了就切下一项，刷新 IO，并记录切换时刻
 * 全程非阻塞，主循环里还能跑按键、LED 等任务
 */
void Beep_Task(void)
{
    uint32_t duration;

    if (s_running == 0)
    {
        return;
    }

    duration = (uint32_t)s_pattern[s_pat_idx] * s_unit_ms;

    if (Delay_Elapsed(s_tick, duration))
    {
        s_pat_idx++;
        if (s_pat_idx >= s_pat_len)
        {
            s_pat_idx = 0;            /* 走完一轮，回去重来 */
        }

        s_tick = Delay_GetTick();
        Beep_Apply((s_pat_idx & 0x01) ? 0 : 1);   /* 偶数项响，奇数项停 */
    }
}
