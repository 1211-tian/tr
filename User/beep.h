#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* 蜂鸣器：PA8
 * BEEP_ACTIVE_LOW = 1 → 低电平响
 * BEEP_ACTIVE_LOW = 0 → 高电平响（当前：低电平实测不响，改用高电平）
 */
#define BEEP_ACTIVE_LOW   0

void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_Toggle(void);   /* 响/停翻转 */

#endif
