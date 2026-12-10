#include "key.h"
#include "systick.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t raw, stable;
    uint32_t t;
} Key;

static Key k1 = {GPIOA, GPIO_Pin_0,  1, 1, 0};
static Key k2 = {GPIOC, GPIO_Pin_13, 1, 1, 0};

static void KEY_InitOne(Key *k)
{
    k->raw = k->stable = GPIO_ReadInputDataBit(k->port, k->pin);
    k->t = SysTick_GetTick();
}

void KEY_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPCEN;

    /* ???? 4.7K ??,???????????? */
    /* PA0:????,CNF=10, MODE=00;ODR=1 ????? */
    GPIOA->CRL &= ~(0xFU << 0);
    GPIOA->CRL |=  (0x8U << 0);
    GPIOA->BSRR = GPIO_BSRR_BS0;

    /* PC13:????,CNF=10, MODE=00;ODR=1 ????? */
    GPIOC->CRH &= ~(0xFU << ((13 - 8) * 4));
    GPIOC->CRH |=  (0x8U << ((13 - 8) * 4));
    GPIOC->BSRR = GPIO_BSRR_BS13;

    KEY_InitOne(&k1);
    KEY_InitOne(&k2);
}

/* ????????:20ms ??,??????? */
static uint8_t KEY_Press(Key *k)
{
    uint8_t v = GPIO_ReadInputDataBit(k->port, k->pin);
    if (v != k->raw) { k->raw = v; k->t = SysTick_GetTick(); }
    if ((SysTick_GetTick() - k->t >= 20U) && (v != k->stable)) {
        k->stable = v;
        return (v == 0);   /* ????? 0 */
    }
    return 0;
}

uint8_t KEY1_Pressed(void)
{
    return KEY_Press(&k1);
}

uint8_t KEY2_Pressed(void)
{
    return KEY_Press(&k2);
}
