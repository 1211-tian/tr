#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

/* DHT11 数据脚：PE6（内部上拉，兼容无外部上拉电阻） */
typedef struct
{
    uint8_t humi_int;      /* 湿度整数 %RH */
    uint8_t humi_dec;      /* 湿度小数 */
    uint8_t temp_int;      /* 温度整数 ℃ */
    uint8_t temp_dec;      /* 温度小数 */
} DHT11_Data;

void    DHT11_Init(void);
/* 返回值：0=成功；1~3=应答超时；4=校验和错误 */
uint8_t DHT11_Read(DHT11_Data *data);

#endif
