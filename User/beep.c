#include "beep.h"

#define BEEP_PORT   GPIOA
#define BEEP_PIN    GPIO_Pin_8

#if BEEP_ACTIVE_LOW
  /* 低电平响（S8550 PNP 驱动）：拉低 = 响，拉高 = 灭 */
  #define BEEP_ON()   (BEEP_PORT->BSRR = GPIO_BSRR_BR8)
  #define BEEP_OFF()  (BEEP_PORT->BSRR = GPIO_BSRR_BS8)
#else
  /* 高电平响：拉高 = 响，拉低 = 灭 */
  #define BEEP_ON()   (BEEP_PORT->BSRR = GPIO_BSRR_BS8)
  #define BEEP_OFF()  (BEEP_PORT->BSRR = GPIO_BSRR_BR8)
#endif

void BEEP_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    /* PA8 推挽输出 50MHz：CNF=00, MODE=11 */
    GPIOA->CRH = (GPIOA->CRH & ~0x0000000FU) | 0x00000003U;
    BEEP_OFF();
}

void BEEP_On(void)
{
    BEEP_ON();
}

void BEEP_Off(void)
{
    BEEP_OFF();
}

/* 蜂鸣器响/停翻转：K2 每按一次切换一次 */
void BEEP_Toggle(void)
{
    static uint8_t beep_state = 0;
    beep_state ^= 1;
    if (beep_state)
        BEEP_ON();
    else
        BEEP_OFF();
}
