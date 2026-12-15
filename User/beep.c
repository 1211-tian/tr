#include "beep.h"

/* 蜂鸣器接 PA8 */
#define BEEP_PORT   GPIOA
#define BEEP_PIN    GPIO_Pin_8

#if BEEP_ACTIVE_LOW
  #define BEEP_ON()   (BEEP_PORT->BSRR = GPIO_BSRR_BR8)   /* 低电平响 */
  #define BEEP_OFF()  (BEEP_PORT->BSRR = GPIO_BSRR_BS8)   /* 高电平灭 */
#else
  #define BEEP_ON()   (BEEP_PORT->BSRR = GPIO_BSRR_BS8)   /* 高电平响 */
  #define BEEP_OFF()  (BEEP_PORT->BSRR = GPIO_BSRR_BR8)   /* 低电平灭 */
#endif

void BEEP_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    gpio.GPIO_Pin   = BEEP_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &gpio);

    BEEP_OFF();   /* 上电默认关闭 */
}

void BEEP_On(void)
{
    BEEP_ON();
}

void BEEP_Off(void)
{
    BEEP_OFF();
}

/* 翻转：直接读输出数据寄存器判断当前电平，无需额外状态变量 */
void BEEP_Toggle(void)
{
    if (BEEP_PORT->ODR & BEEP_PIN)
        BEEP_OFF();
    else
        BEEP_ON();
}
