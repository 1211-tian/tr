#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"          /* TaskHandle_t */

typedef void (*KEY_Callback)(void);

void KEY_Init(void);
void KEY_SetCallback(uint8_t key_id, KEY_Callback cb);   /* key_id: 1=K1(PA0), 2=K2(PC13) */
void KEY_BindTask(TaskHandle_t h);                        /* 绑定按键任务，ISR 用通知唤醒 */
uint8_t KEY_Read(uint8_t key_id);                         /* 读按键电平：key_id 1=K1, 2=K2；返回 1=高 0=低 */

#endif
