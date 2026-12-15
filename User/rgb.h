#ifndef __RGB_H
#define __RGB_H

#include "stm32f10x.h"

/* 七色灯：PB5=R, PB0=G, PB1=B，低电平点亮（共阳） */
void RGB_Init(void);
void RGB_Set(uint8_t r, uint8_t g, uint8_t b);   /* r/g/b: 1=亮, 0=灭 */
void RGB_Off(void);
void RGB_NextColor(void);
void RGB_Color(uint8_t idx);   /* 指定颜色：0红 1绿 2蓝 3黄 4紫 5青 6白 */

#endif
