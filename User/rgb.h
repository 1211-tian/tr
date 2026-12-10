#ifndef __RGB_H
#define __RGB_H

#include "stm32f10x.h"

/* 七色灯：PB5=R, PB0=G, PB1=B，低电平点亮 */
void RGB_Init(void);
void RGB_Set(uint8_t r, uint8_t g, uint8_t b);   /* r/g/b: 1=亮, 0=灭 */
void RGB_Off(void);
void RGB_NextColor(void);

#endif
