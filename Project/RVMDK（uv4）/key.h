#ifndef __KEY_H
#define __KEY_H

#include "main.h"

#define KEY1_PORT   GPIOA
#define KEY1_PIN    GPIO_PIN_0    /* EXTI0 → 控制 RGB 灯 */
#define KEY2_PORT   GPIOA
#define KEY2_PIN    GPIO_PIN_1    /* EXTI1 → 控制蜂鸣器 */

void KEY_Init(void);

#endif
