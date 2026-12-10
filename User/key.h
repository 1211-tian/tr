#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/* 按键（野火指南者）：K1=PA0, K2=PC13，外部 4.7K 上拉，按下接地 = 低电平 0 */
void KEY_Init(void);

uint8_t KEY1_Pressed(void);   /* 返回 1 = K1 新按下一次 */
uint8_t KEY2_Pressed(void);   /* 返回 1 = K2 新按下一次 */

#endif
