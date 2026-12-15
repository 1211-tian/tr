#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* 蜂鸣器：PA8，高电平响。
 * 若你的板子是低电平响（S8550 PNP 驱动），把下面改成 1 即可。 */
#define BEEP_ACTIVE_LOW   0

void BEEP_Init(void);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_Toggle(void);

#endif
