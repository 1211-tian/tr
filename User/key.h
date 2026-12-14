#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/* 野火指南者：K1=PA0 → EXTI0，K2=PC13 → EXTI13，按下接地=低电平 */
#define KEY1_PORT   GPIOA
#define KEY1_PIN    GPIO_Pin_0
#define KEY2_PORT   GPIOC
#define KEY2_PIN    GPIO_Pin_13

void KEY_Init(void);

#endif
