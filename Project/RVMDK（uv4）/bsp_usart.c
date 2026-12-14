/**
 * bsp_usart.c - ??????
 * ??(RXNE)????????????????;
 * ???? USART1_GetChar() ??????,????????????
 * ??:PA9(TX) -> USB??? RX,PA10(RX) -> USB??? TX,GND ??
 * ?:STM32F10x ?????
 */

#include "bsp_usart.h"

#define RX_BUF_SIZE  128

/* ---------- ????? ---------- */
typedef struct {
    volatile uint8_t  buf[RX_BUF_SIZE];
    volatile uint16_t head;   /* ???:????? */
    volatile uint16_t tail;   /* ???:????? */
} RingBuf_t;

static RingBuf_t s_rx;

static void RingBuf_Push(RingBuf_t *rb, uint8_t d)
{
    uint16_t next = (rb->head + 1) % RX_BUF_SIZE;
    if (next != rb->tail)          /* ????? */
    {
        rb->buf[rb->head] = d;
        rb->head = next;
    }
}

/* ?????:?????? */
uint8_t USART1_GetChar(uint8_t *ch)
{
    if (s_rx.head == s_rx.tail)    /* ? */
    {
        return 0;
    }
    *ch = s_rx.buf[s_rx.tail];
    s_rx.tail = (s_rx.tail + 1) % RX_BUF_SIZE;
    return 1;
}

/* ---------- GPIO: PA9 ????(TX), PA10 ????(RX) ---------- */
static void USART1_GPIO_Config(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_USART1 |
                           RCC_APB2Periph_AFIO, ENABLE);

    gpio.GPIO_Pin   = GPIO_Pin_9;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin  = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);
}

/* ---------- NVIC: ?? USART1 ???? ---------- */
static void USART1_NVIC_Config(void)
{
    NVIC_InitTypeDef nvic;

    nvic.NVIC_IRQChannel                   = USART1_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority        = 1;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
}

void USART1_Init(uint32_t baud)
{
    USART_InitTypeDef usart;

    USART1_GPIO_Config();

    usart.USART_BaudRate            = baud;
    usart.USART_WordLength          = USART_WordLength_8b;
    usart.USART_StopBits            = USART_StopBits_1;
    usart.USART_Parity              = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &usart);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);

    USART1_NVIC_Config();
}

/* ???????? */
void USART1_SendByte(uint8_t ch)
{
    USART_SendData(USART1, ch);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
    {
    }
}

void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte((uint8_t)(*str++));
    }
}

/* ---------- ??????:???,????? ---------- */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        uint8_t ch = (uint8_t)USART_ReceiveData(USART1);
        RingBuf_Push(&s_rx, ch);
    }
}

/* printf ??????1(Keil ?? Use MicroLIB) */
int fputc(int ch, FILE *f)
{
    USART1_SendByte((uint8_t)ch);
    return ch;
}
