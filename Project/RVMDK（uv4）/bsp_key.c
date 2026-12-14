#include "bsp_key.h"

void KEY_Init(void)
{
    GPIO_InitTypeDef gpio;

    /* KEY1: PA0 ????,????? */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK, ENABLE);
    gpio.GPIO_Pin  = KEY1_GPIO_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(KEY1_GPIO_PORT, &gpio);

    /* KEY2: PC13 ????,????? */
    RCC_APB2PeriphClockCmd(KEY2_GPIO_CLK, ENABLE);
    gpio.GPIO_Pin  = KEY2_GPIO_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY2_GPIO_PORT, &gpio);
}
