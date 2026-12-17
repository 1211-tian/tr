#include "usart.h"

/* 接收环形缓冲区 */
#define RX_BUF_SIZE  16
static volatile uint8_t  s_rx_buf[RX_BUF_SIZE];
static volatile uint16_t s_rx_head = 0;
static volatile uint16_t s_rx_tail = 0;

void USART1_Init(void)
{
    /* 使能 AFIO / GPIOA / USART1 时钟 */
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;

    /* PA9=TX：复用推挽输出 CNF=10 MODE=11 -> 0xB */
    GPIOA->CRH &= ~(0xFU << 4);
    GPIOA->CRH |=  (0xBU << 4);
    /* PA10=RX：浮空输入 CNF=01 MODE=00 -> 0x4 */
    GPIOA->CRH &= ~(0xFU << 8);
    GPIOA->CRH |=  (0x4U << 8);

    /* 波特率 115200：72MHz / 115200 = 625 = 0x271 */
    USART1->BRR = 0x271;
    /* UE(bit13)=1, TE(bit3)=1, RE(bit2)=1, RXNEIE(bit5)=1 */
    USART1->CR1 = (1U << 13) | (1U << 3) | (1U << 2) | (1U << 5);

    /* 使能 USART1 中断通道。
     * 用与裸机版完全一致的“直接写 ISER”方式：中断保持复位默认优先级 0
     * （高于 FreeRTOS 可管理范围），ISR 内不调用任何 FreeRTOS API，
     * 只写环形缓冲，因此绝对安全，且不受 NVIC 优先级分组配置时序影响。 */
    NVIC->ISER[USART1_IRQn >> 5] = (1U << (USART1_IRQn & 0x1FU));
}

/* 串口接收中断：只写缓冲区，不做业务逻辑 */
void USART1_IRQHandler(void)
{
    uint8_t ch;
    uint16_t next;

    if ((USART1->SR & (1U << 5)) != 0)        /* RXNE */
    {
        ch = (uint8_t)(USART1->DR & 0xFFU);   /* 读 DR 清标志 */
        next = (s_rx_head + 1U) % RX_BUF_SIZE;
        if (next != s_rx_tail)                /* 缓冲未满才写 */
        {
            s_rx_buf[s_rx_head] = ch;
            s_rx_head = next;
        }
    }
}

/* 主循环取字符：取到返回 1，空返回 0 */
uint8_t USART_GetChar(uint8_t *ch)
{
    if (s_rx_head != s_rx_tail)
    {
        *ch = s_rx_buf[s_rx_tail];
        s_rx_tail = (s_rx_tail + 1U) % RX_BUF_SIZE;
        return 1;
    }
    return 0;
}

/* 发送单字节：等 TXE(bit7) 置位再写 DR */
void USART_SendChar(uint8_t ch)
{
    while ((USART1->SR & (1U << 7)) == 0) { }
    USART1->DR = ch;
}

/* 发送字符串 */
void USART_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART_SendChar((uint8_t)(*str++));
    }
}
