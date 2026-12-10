#include "stm32f10x.h"
#include "systick.h"
#include "rgb.h"
#include "beep.h"
#include "key.h"

/* ============================================================
 * 野火指南者 · 按键控制七色灯 + 蜂鸣器
 *   K1(PA0)：七色灯 亮/灭
 *   K2(PC13)：蜂鸣器 响/停
 * ============================================================ */

#define COLOR_INTERVAL_MS   300U     /* 七色轮播间隔 */

int main(void)
{
    uint8_t led_on = 1;              /* 上电灯亮 */
    uint8_t beep_on = 0;             /* 上电蜂鸣器关 */
    uint32_t last_color = 0;

    SysTick_Init();
    RGB_Init();
    BEEP_Init();
    KEY_Init();

    while (1)
    {
        /* K1：切换七色灯 */
        if (KEY1_Pressed()) {
            led_on = !led_on;
            if (led_on) RGB_Init();  /* 重新显示当前颜色并继续轮播 */
            else        RGB_Off();   /* 全灭 */
        }

        /* K2：切换蜂鸣器 */
        if (KEY2_Pressed()) {
            beep_on = !beep_on;
            if (beep_on) BEEP_On();
            else         BEEP_Off();
        }

        /* 非阻塞七色轮播 */
        if (led_on && (SysTick_GetTick() - last_color >= COLOR_INTERVAL_MS)) {
            last_color = SysTick_GetTick();
            RGB_NextColor();
        }
    }
}