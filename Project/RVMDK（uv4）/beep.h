#ifndef __BEEP_H
#define __BEEP_H

#include "main.h"

#define BEEP_PORT   GPIOB
#define BEEP_PIN    GPIO_PIN_12
#define BEEP_ON     GPIO_PIN_SET
#define BEEP_OFF    GPIO_PIN_RESET

void BEEP_Init(void);
void BEEP_Toggle(void);

#endif
