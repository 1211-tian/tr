#include "beep.h"

#define BEEP_PORT   GPIOA
#define BEEP_PIN    GPIO_Pin_8
#define BEEP_ON()   (BEEP_PORT->BSRR = GPIO_BSRR_BS8)
#define BEEP_OFF()  (BEEP_PORT->BSRR = GPIO_BSRR_BR8)

void BEEP_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    /* PA8 ???? 50MHz:CNF=00, MODE=11 */
    GPIOA->CRH = (GPIOA->CRH & ~0x0000000FU) | 0x00000003U;
    BEEP_OFF();
}

void BEEP_On(void)
{
    BEEP_ON();
}

void BEEP_Off(void)
	BEEP_ON();
	
{
    BEEP_OFF();
}
