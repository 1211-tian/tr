#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

/* USART1(PA9/PA10, 115200-8N1) 接收命令：
 * 中断只把字符放入环形缓冲，主循环用 USART_GetChar() 取。
 * 返回 1 表示取到一个字符（存入 *ch），返回 0 表示缓冲为空。 */
void     USART1_Init(void);
uint8_t  USART_GetChar(uint8_t *ch);

/* 发送：把温湿度上报到串口助手 */
void USART_SendChar(uint8_t ch);
void USART_SendString(const char *str);

#endif
