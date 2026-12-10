#include "systick.h"

/* 1ms 时基计数器，由 SysTick 中断递增 */
static volatile uint32_t g_ms = 0;

void SysTick_Handler(void)
{
    g_ms++;
}

void SysTick_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000U);   /* 1ms 中断一次 */
}

uint32_t SysTick_GetTick(void)
{
    return g_ms;
}
