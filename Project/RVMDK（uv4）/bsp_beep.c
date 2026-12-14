#include "bsp_beep.h"

void BEEP_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    gpio.GPIO_Pin   = BEEP_GPIO_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &gpio);

    GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);   /* ???? */
}

void BEEP_Toggle(void)
{
    BEEP_GPIO_PORT->ODR ^= BEEP_GPIO_PIN;
}
