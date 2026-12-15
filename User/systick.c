#include "systick.h"

/* 毫秒计数器：只在中断中写、主循环中读，故声明为 volatile */
static volatile uint32_t s_tick_ms = 0;

/**
 * @brief  初始化 SysTick，每 1ms 中断一次
 * @note   SystemCoreClock 来自 system_stm32f10x.c（通常 72MHz）。
 *         SysTick 使用内核时钟(HCLK)作为时钟源，重装载值 = SystemCoreClock/1000 - 1，
 *         因此中断周期精确为 1ms，误差只取决于晶振精度，与软件循环、编译优化无关。
 */
void SysTick_Init(void)
{
    /* 返回 0 表示配置成功；SystemCoreClock/1000 = 72000 < 0xFFFFFF，必然成功 */
    SysTick_Config(SystemCoreClock / 1000U);
}

/**
 * @brief  SysTick 中断服务函数：每 1ms 自增一次
 * @note   中断里只做计数器自增，不调用任何业务逻辑，保证时基稳定无抖动。
 */
void SysTick_Handler(void)
{
    s_tick_ms++;
}

/**
 * @brief  获取系统启动以来的毫秒数
 */
uint32_t SysTick_GetTick(void)
{
    return s_tick_ms;
}
