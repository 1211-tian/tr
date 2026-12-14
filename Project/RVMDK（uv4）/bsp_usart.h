#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"
#include <stdio.h>

/* ????:USART1,PA9(TX) / PA10(RX) */
#define DEBUG_USART        USART1
#define DEBUG_USART_BAUD   115200

void USART1_Init(uint32_t baud);
void USART1_SendByte(uint8_t ch);
void USART1_SendString(const char *str);

/* ???????????:??1????,0??????? */
uint8_t USART1_GetChar(uint8_t *ch);

#endif /* __BSP_USART_H */
