#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"

int main(void)
{
    /* 第 1 步：SysTick 1ms 计时 */
    Delay_Init();

    /* 第 2 步：蜂鸣器 IO 初始化（默认静音） */
    Beep_Init();

    /* 开机提示：滴—— 100ms（这里用阻塞延时，直白好懂） */
    Beep_On();
    Delay_a(100);
    Beep_Off();

    /* 第 3 步：配置节奏并启动状态机
       响 200ms、停 800ms，一直交替；想改就改这两个数 */
    Beep_SetTime(200, 800);
    Beep_Start();

    while (1)
    {
        /* 状态机靠 tick 判断，不阻塞，下面可以随便加别的任务 */
        Beep_Task();

        /* 比如：
           Key_Scan();
           LED_Task();
           完全不影响蜂鸣器节奏
        */
    }
}