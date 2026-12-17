#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

/* DHT11 数据脚：PE6（野火指南者原理图第3页 U16 的 DATA 网络）
 * 板上无外部上拉电阻，MCU 侧用开漏输出 + 内部上拉（说明书 5.1） */
typedef struct
{
    uint8_t humi_int;      /* 湿度整数 %RH */
    uint8_t humi_dec;      /* 湿度小数 */
    uint8_t temp_int;      /* 温度整数 ℃ */
    uint8_t temp_dec;      /* 温度小数 */
} DHT11_Data;

void    DHT11_Init(void);
/* 返回值：0=成功；1=未检测到应答低电平；2/3=应答段超时；
 *         4=校验和错误；5=数据位超时 */
uint8_t DHT11_Read(DHT11_Data *data);

#endif
