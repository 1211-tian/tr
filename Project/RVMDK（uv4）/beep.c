#include "key.h"
#include "beep.h"

/* rgb.c ?????,????????? */
extern void RGB_NextColor(void);

void KEY_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* K1:PA0 ????,????? */
    gpio.Pin  = KEY1_PIN;
    gpio.Mode = GPIO_MODE_IT_FALLING;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY1_PORT, &gpio);

    /* K2:PA1 ?? */
    gpio.Pin = KEY2_PIN;
    HAL_GPIO_Init(KEY2_PORT, &gpio);

    /* NVIC:???????? */
    HAL_NVIC_SetPriority(EXTI0_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
    HAL_NVIC_SetPriority(EXTI1_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
}

/* ????:?????,???????? */
static void KEY_Debounce(void)
{
    volatile uint32_t i;
    for (i = 0; i < 10000; i++) { __NOP(); }
}

/* ?? EXTI ????????? */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    KEY_Debounce();

    if (GPIO_Pin == KEY1_PIN)
    {
        /* ??????(???)?,?? RGB ?? */
        if (HAL_GPIO_ReadPin(KEY1_PORT, KEY1_PIN) == GPIO_PIN_RESET)
            RGB_NextColor();
    }
    else if (GPIO_Pin == KEY2_PIN)
    {
        /* K2 ????? */
        if (HAL_GPIO_ReadPin(KEY2_PORT, KEY2_PIN) == GPIO_PIN_RESET)
            BEEP_Toggle();
    }
}
