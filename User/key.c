#include "key.h"

/* K1 = PA0 -> EXTI0；K2 = PC13 -> EXTI15_10 中的 EXTI13 */
#define KEY1_PORT   GPIOA
#define KEY1_PIN    GPIO_Pin_0
#define KEY2_PORT   GPIOC
#define KEY2_PIN    GPIO_Pin_13

#define EXTI_LINE0   (1UL << 0)
#define EXTI_LINE13  (1UL << 13)

static KEY_Callback s_cb_key1 = 0;
static KEY_Callback s_cb_key2 = 0;

void KEY_SetCallback(uint8_t key_id, KEY_Callback cb)
{
    if (key_id == 1)      s_cb_key1 = cb;
    else if (key_id == 2) s_cb_key2 = cb;
}

void KEY_Init(void)
{
    GPIO_InitTypeDef gpio;
    NVIC_InitTypeDef nvic;

    /* 外部中断必须开 AFIO 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_AFIO, ENABLE);

    /* PA0 / PC13 上拉输入（按键按下接地 = 低电平） */
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;

    gpio.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &gpio);
    gpio.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &gpio);

    /* 引脚映射到外部中断线 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    /* 下降沿触发 + 使能中断（直接写寄存器，
     * 因为工程 FWlib 组未编译 stm32f10x_exti.c，用库函数会链接报错） */
    EXTI->FTSR |= (EXTI_LINE0 | EXTI_LINE13);
    EXTI->RTSR &= ~(EXTI_LINE0 | EXTI_LINE13);
    EXTI->IMR  |= (EXTI_LINE0 | EXTI_LINE13);
    EXTI->PR   =  (EXTI_LINE0 | EXTI_LINE13);   /* 清上电残留标志 */

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    nvic.NVIC_IRQChannelPreemptionPriority = 2;
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd                = ENABLE;

    nvic.NVIC_IRQChannel = EXTI0_IRQn;
    NVIC_Init(&nvic);
    nvic.NVIC_IRQChannel = EXTI15_10_IRQn;   /* PC13 属于 EXTI15_10 */
    NVIC_Init(&nvic);
}

/* 软件消抖：纯 NOP 空转，不依赖任何定时器 */
static void KEY_Debounce(void)
{
    volatile uint32_t i;
    for (i = 0; i < 20000; i++) { __NOP(); }
}

void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & EXTI_LINE0)
    {
        EXTI->PR = EXTI_LINE0;          /* 写 1 清标志 */
        KEY_Debounce();
        if (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_RESET)
        {
            if (s_cb_key1) s_cb_key1();
        }
    }
}

void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & EXTI_LINE13)
    {
        EXTI->PR = EXTI_LINE13;
        KEY_Debounce();
        if (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_RESET)
        {
            if (s_cb_key2) s_cb_key2();
        }
    }
}
