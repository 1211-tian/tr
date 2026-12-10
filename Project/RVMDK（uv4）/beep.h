#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* 蜂鸣器：PA8，经 S8550(PNP) 驱动 —— 低电平响
 * BEEP_ACTIVE_LOW = 1 → 低电平响（当前，指南者原理图）
 * 若按 K2 仍不响，把它改成 0 试高电平响
 */
#define BEEP_ACTIVE_LOW   0

void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);

#endif
