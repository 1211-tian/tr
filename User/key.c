#include "key.h"
#include "FreeRTOS.h"
#include "task.h"

/* K1 = PA0 -> EXTI0；K2 = PC13 -> EXTI15_10 中的 EXTI13 */
#define KEY1_PORT   GPIOA
#define KEY1_PIN    GPIO_Pin_0
#define KEY2_PORT   GPIOC
#define KEY2_PIN    GPIO_Pin_13

#define EXTI_LINE0   (1UL << 0)
#define EXTI_LINE13  (1UL << 13)

/* 等待按键的任务句柄：ISR 用任务通知唤醒它（FromISR 安全） */
static TaskHandle_t s_key_task = NULL;

/* 兼容旧接口：FreeRTOS 版本用任务通知，回调保留空实现 */
void KEY_SetCallback(uint8_t key_id, KEY_Callback cb)
{
    (void)key_id;
    (void)cb;
}

void KEY_BindTask(TaskHandle_t h)
{
    s_key_task = h;
}

/* 读取按键当前电平：1=高电平，0=低电平。
 * 任务用它配合"空闲电平"判断按下沿，不依赖硬件是高有效还是低有效。 */
uint8_t KEY_Read(uint8_t key_id)
{
    if (key_id == 1U)
        return (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) ? 1U : 0U;
    return (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_SET) ? 1U : 0U;
}

void KEY_Init(void)
{
    GPIO_InitTypeDef gpio;
    NVIC_InitTypeDef nvic;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_AFIO, ENABLE);

    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &gpio);
    gpio.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &gpio);

    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    /* 双边沿触发：按下、松开都进中断，由按键任务判断"按下沿"。
     * 好处：不依赖按键是高有效还是低有效，K1/K2 接法不同也能正常工作。 */
    EXTI->FTSR |= (EXTI_LINE0 | EXTI_LINE13);
    EXTI->RTSR |= (EXTI_LINE0 | EXTI_LINE13);
    EXTI->IMR  |= (EXTI_LINE0 | EXTI_LINE13);
    EXTI->PR   =  (EXTI_LINE0 | EXTI_LINE13);

    /* 全部 4 位用作抢占优先级，与 configPRIO_BITS=4 一致。
     * 抢占优先级 6 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY(5)，
     * 因此 ISR 内可安全调用 xTaskNotifyFromISR。 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    nvic.NVIC_IRQChannelPreemptionPriority = 6;
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd                = ENABLE;

    nvic.NVIC_IRQChannel = EXTI0_IRQn;
    NVIC_Init(&nvic);
    nvic.NVIC_IRQChannel = EXTI15_10_IRQn;   /* PC13 属于 EXTI15_10 */
    NVIC_Init(&nvic);
}

/* ISR 只清标志 + 发通知（eSetBits：K1=bit0, K2=bit1），不做空转消抖。
 * 消抖与边沿判断放在按键任务里用内核节拍完成，响应更快、且不阻塞中断。 */
void EXTI0_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (EXTI->PR & EXTI_LINE0)
    {
        EXTI->PR = EXTI_LINE0;
        if (s_key_task != NULL)
            xTaskNotifyFromISR(s_key_task, (1UL << 0), eSetBits,
                               &xHigherPriorityTaskWoken);
    }
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void EXTI15_10_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (EXTI->PR & EXTI_LINE13)
    {
        EXTI->PR = EXTI_LINE13;
        if (s_key_task != NULL)
            xTaskNotifyFromISR(s_key_task, (1UL << 1), eSetBits,
                               &xHigherPriorityTaskWoken);
    }
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
