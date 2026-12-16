#include "delay.h"

/* 用内核 DWT 周期计数器做微秒延时，不占用 SysTick（SysTick 留给 1ms 时基）。
 * 本工程 CMSIS 版本较老、未定义 DWT 符号，故直接用寄存器绝对地址访问。
 * Cortex-M3 的 DWT 是标配，这些地址在 STM32F103 上均有效。 */
#define DWT_CTRL_ADDR   0xE0001000UL
#define DWT_CYCCNT_ADDR 0xE0001004UL
#define DEMCR_ADDR      0xE000EDFCUL

#define REG32(addr)     (*(volatile uint32_t *)(addr))

#define DEMCR_TRCENA    (1UL << 24)   /* 使能跟踪/DWT */
#define DWT_CYCCNTENA   (1UL << 0)    /* 使能 cycle counter */

void Delay_Init(void)
{
    /* 关键修复：重新按 RCC 寄存器计算真实系统时钟。
     * 标准库里 SystemCoreClock 变量可能停留在默认值 16MHz，
     * 导致 Delay_us 算出的延时只有实际的 1/4.5，DHT11 起始信号太短不应答。 */
    SystemCoreClockUpdate();
    /* 兜底：本工程 HSE=8MHz、PLL 9 倍频，正常应为 72MHz；异常时强制校正 */
    if (SystemCoreClock < 60000000UL)
    {
        SystemCoreClock = 72000000UL;
    }

    REG32(DEMCR_ADDR) |= DEMCR_TRCENA;      /* 使能 DWT */
    REG32(DWT_CYCCNT_ADDR) = 0;
    REG32(DWT_CTRL_ADDR) |= DWT_CYCCNTENA;  /* 启动计数器 */
}

void Delay_us(uint32_t us)
{
    uint32_t start = REG32(DWT_CYCCNT_ADDR);
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);

    while ((REG32(DWT_CYCCNT_ADDR) - start) < ticks)
    {
    }
}
