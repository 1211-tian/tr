#include "key.h"
#include "rgb.h"
#include "beep.h"

/*
 * 按键采用外部中断（EXTI）方式，不使用任何定时器，也不在主循环扫描。
 * K1 = PA0 → EXTI0      → 自动闪开/关（开后每 0.5s 自动换色）
 * K2 = PC13 → EXTI13    → 蜂鸣器响/停翻转
 */

/* EXTI 寄存器操作（工程未编译 stm32f10x_exti.c，故不用库函数） */
#define EXTI_LINE0   (1UL << 0)
#define EXTI_LINE13  (1UL << 13)

void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 打开 GPIOA、GPIOC 和 AFIO 时钟（配外部中断必须开 AFIO） */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);

    /* K1：PA0 上拉输入（外部已有上拉，内部上拉作双保险） */
    GPIO_InitStructure.GPIO_Pin   = KEY1_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    /* K2：PC13 上拉输入 */
    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    /* 把引脚映射到外部中断线：PA0→EXTI0，PC13→EXTI13 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    /* EXTI0 / EXTI13：下降沿触发 + 使能中断（直接写寄存器） */
    EXTI->FTSR |= (EXTI_LINE0 | EXTI_LINE13);   /* 下降沿触发选择 */
    EXTI->RTSR &= ~(EXTI_LINE0 | EXTI_LINE13);  /* 关上升沿 */
    EXTI->IMR  |= (EXTI_LINE0 | EXTI_LINE13);   /* 中断使能（不使能事件） */
    EXTI->PR   =  (EXTI_LINE0 | EXTI_LINE13);   /* 写1清掉上电时的残留标志 */

    /* NVIC：使能两个中断通道 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* PC13 属于 EXTI15_10，中断向量是 EXTI15_10_IRQn */
    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/* 软件消抖：纯软件空操作延时，不依赖任何定时器 */
static void KEY_Debounce(void)
{
    volatile uint32_t i;
    for (i = 0; i < 20000; i++) { __NOP(); }
}

/* EXTI0 中断服务函数：K1 按下 → 自动闪开/关 */
void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & EXTI_LINE0)
    {
        EXTI->PR = EXTI_LINE0;   /* 写1清中断标志 */
        KEY_Debounce();
        if (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_RESET)
            RGB_AutoBlink_Toggle();
    }
}

/* EXTI15_10 中断服务函数：EXTI13(K2) 按下 → 蜂鸣器翻转 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & EXTI_LINE13)
    {
        EXTI->PR = EXTI_LINE13;
        KEY_Debounce();
        if (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_RESET)
            BEEP_Toggle();
    }
}
