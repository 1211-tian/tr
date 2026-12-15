#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "stm32f10x.h"

/* SysTick 产生 1ms 时基，供全系统精准定时使用 */
void     SysTick_Init(void);
uint32_t SysTick_GetTick(void);

#endif
