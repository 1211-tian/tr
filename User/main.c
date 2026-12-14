#include "stm32f10x.h"
#include "rgb.h"
#include "beep.h"
#include "key.h"
#include "systick.h"

int main(void)
{
    /* 系统时钟在启动文件调用的 SystemInit() 中已配置，无需重复 */

    RGB_Init();     /* RGB 灯：PB5=R, PB0=G, PB1=B */
    BEEP_Init();    /* 蜂鸣器：PA8，高电平响 */
    KEY_Init();     /* K1=PA0→EXTI0, K2=PC13→EXTI13，中断方式 */
    SysTick_Init(); /* 启动 1ms 时基，驱动 RGB 自动闪 */

    while (1)
    {
        /* 主循环不扫描按键，按键全部由外部中断处理 */
    }
}
