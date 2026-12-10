#include "rgb.h"

/* ????:R?G?B?RG?RB?GB?RGB */
static const uint8_t color[7][3] = {
    {1,0,0}, {0,1,0}, {0,0,1}, {1,1,0},
    {1,0,1}, {0,1,1}, {1,1,1}
};
static uint8_t index = 0;   /* ?????? */

void RGB_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    /* PB0/PB1/PB5 ???? 50MHz:CNF=00, MODE=11 */
    GPIOB->CRL &= ~((0xFU << (0 * 4)) | (0xFU << (1 * 4)));
    GPIOB->CRL |=  ((0x3U << (0 * 4)) | (0x3U << (1 * 4)));
    /* PB5 ? CRH ?? 0~3 */
    GPIOB->CRH &= ~(0xFU << 0);
    GPIOB->CRH |=  (0x3U << 0);
    /* ?????,????????? */
    index = 0;
    RGB_Set(color[index][0], color[index][1], color[index][2]);
}

void RGB_Set(uint8_t r, uint8_t g, uint8_t b)
{
    if (r) GPIOB->BRR = GPIO_BRR_BR5; else GPIOB->BSRR = GPIO_BSRR_BS5;
    if (g) GPIOB->BRR = GPIO_BRR_BR0; else GPIOB->BSRR = GPIO_BSRR_BS0;
    if (b) GPIOB->BRR = GPIO_BRR_BR1; else GPIOB->BSRR = GPIO_BSRR_BS1;
}

void RGB_Off(void)
{
    RGB_Set(0, 0, 0);
}

void RGB_NextColor(void)
{
    index = (index + 1) % 7;
    RGB_Set(color[index][0], color[index][1], color[index][2]);
}
