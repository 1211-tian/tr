#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

typedef void (*KEY_Callback)(void);

void KEY_Init(void);
void KEY_SetCallback(uint8_t key_id, KEY_Callback cb);   /* key_id: 1=K1(PA0), 2=K2(PC13) */

#endif
