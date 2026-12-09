#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"

int main(void)
{
    /* 第 1 步：SysTick 1ms 计时 */
    Delay_Init();

    /* 第 2 步：蜂鸣器 IO 初始化（默认静音） */
    Beep_Init();

    /* 开机"滴"一声，用来确认蜂鸣器好使 */
    Beep_On();
    Delay_a(100);
    Beep_Off();

    /* 第 3 步：启动 SOS —— · · · - - - · · · ，无限循环
       参数是"单位时长"：短音 = 1u，长音 = 3u，200ms 时整段约 6.8 秒
       想让节奏快一点就传 100，慢一点就传 300 */
    Beep_SosStart(BEEP_SOS_UNIT_MS_DEFAULT);

    while (1)
    {
        /* SOS 状态机靠 tick 判断，不阻塞；
           下面可以照常加按键、LED 等任务，互不影响 */
        Beep_Task();

        /* 比如：
           Key_Scan();
           LED_Task();
        */
    }
}
