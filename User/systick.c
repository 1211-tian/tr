#include "systick.h"
#include "FreeRTOS.h"
#include "task.h"

/* ============================================================
 * FreeRTOS 移植说明
 * ------------------------------------------------------------
 * 裸机版本里本文件用 SysTick 做 1ms 时基，并自己实现 SysTick_Handler。
 * 移植到 FreeRTOS 后：
 *   - SysTick 由内核接管（1ms 节拍 = configTICK_RATE_HZ），
 *     SysTick_Handler 已由 port.c 提供，本文件绝不能再定义，否则重复定义。
 *   - 原来的 SysTick_GetTick() 改为返回内核节拍计数 xTaskGetTickCount()，
 *     便于"用滴答系统时钟替代 delay"的任务打时间戳。
 * ============================================================ */

/* 保留空实现以兼容旧代码调用；节拍时钟由 vTaskStartScheduler() 启动。 */
void SysTick_Init(void)
{
    /* 不再配置 SysTick —— 由 FreeRTOS 内核在启动调度器时配置。 */
}

/**
  * @brief  返回系统启动以来的毫秒数（基于 FreeRTOS 1ms 节拍）
  */
uint32_t SysTick_GetTick(void)
{
    return (uint32_t)xTaskGetTickCount();
}
