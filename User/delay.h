#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/* 微秒延时：基于 DWT->CYCCNT（Cortex-M3 内核 cycle counter）
 * 使用前先调用 Delay_Init()；SystemCoreClock 来自 system_stm32f10x.c */
void Delay_Init(void);
void Delay_us(uint32_t us);

#endif
