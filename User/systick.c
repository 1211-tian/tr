#include "systick.h"
#include "rgb.h"

/* 1ms 时基计数器，由 SysTick 中断递增 */
static volatile uint32_t g_ms = 0;

void SysTick_Handler(void)
{
    g_ms++;
    RGB_BlinkTick();   /* 每 1ms 累计，500ms 时自动换色 */
}

void SysTick_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000U);   /* 1ms 中断一次 */
}

uint32_t SysTick_GetTick(void)
{
    return g_ms;
}
