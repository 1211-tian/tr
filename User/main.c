/**
 * main_allinone.c - 图片流程（纯寄存器版）
 *
 * 特点：只 include "stm32f10x.h" 一个头文件；USART/GPIO/NVIC 全部用寄存器
 *       直接操作，不调用 USART_Init 等库函数，因此不需要工程里添加
 *       stm32f10x_usart.c / stm32f10x_gpio.c 等库文件，也不需要 MicroLIB。
 *
 * 功能：USART1(PA9/PA10, 115200-8N1) 中断接收 -> 环形缓冲 -> 主循环回响；
 *       KEY1(PA0) 翻转 LED2(PB1)，KEY2(PC13) 翻转 BEEP(PB8)。
 * 兼容 Keil ARMCC V5（C90）：变量声明均在语句块开头。
 */

#include "stm32f10x.h"

/* ================= 引脚配置（按你的开发板修改） ================= */
#define LED2_PORT   GPIOB
#define LED2_PIN    (1U << 1)     /* PB1 */
#define BEEP_PORT   GPIOB
#define BEEP_PIN    (1U << 8)     /* PB8 */
#define KEY1_PORT   GPIOA
#define KEY1_PIN    (1U << 0)     /* PA0，按下为高 */
#define KEY2_PORT   GPIOC
#define KEY2_PIN    (1U << 13)    /* PC13，按下为低 */

#define KEY1_DOWN() ((KEY1_PORT->IDR & KEY1_PIN) != 0)
#define KEY2_DOWN() ((KEY2_PORT->IDR & KEY2_PIN) == 0)

#define RX_BUF_SIZE  128

/* ================= 接收环形缓冲区 ================= */
static volatile uint8_t  s_rx_buf[RX_BUF_SIZE];
static volatile uint16_t s_rx_head = 0;
static volatile uint16_t s_rx_tail = 0;

/* ================= 软件延时 ================= */
static void Delay_ms(uint32_t ms)
{
    uint32_t i;
    while (ms--)
    {
        for (i = 0; i < 8000; i++)
        {
            __NOP();
        }
    }
}

/* ================= USART1 发送一字节（TXE = SR bit7） ================= */
static void UART_SendByte(uint8_t ch)
{
    USART1->DR = ch;
    while ((USART1->SR & (1U << 7)) == 0)
    {
    }
}

static void UART_SendStr(const char *s)
{
    while (*s != '\0')
    {
        UART_SendByte((uint8_t)(*s++));
    }
}

/* ================= 初始化：全部寄存器操作 ================= */
static void Board_Init(void)
{
    /* 使能 AFIO / GPIOA / GPIOB / GPIOC / USART1 时钟 */
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPAEN |
                    RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN |
                    RCC_APB2ENR_USART1EN;

    /* PA9 = TX：复用推挽输出 CNF=10 MODE=11 -> 0xB */
    GPIOA->CRH &= ~(0xFU << 4);
    GPIOA->CRH |=  (0xBU << 4);
    /* PA10 = RX：浮空输入 CNF=01 MODE=00 -> 0x4 */
    GPIOA->CRH &= ~(0xFU << 8);
    GPIOA->CRH |=  (0x4U << 8);

    /* PB1 LED2：推挽输出 50MHz */
    GPIOB->CRL &= ~(0xFU << 4);
    GPIOB->CRL |=  (0x3U << 4);
    LED2_PORT->BSRR = LED2_PIN;      /* 灭 */

    /* PB8 BEEP：推挽输出 50MHz */
    GPIOB->CRH &= ~(0xFU << 0);
    GPIOB->CRH |=  (0x3U << 0);
    BEEP_PORT->BRR = BEEP_PIN;       /* 关 */

    /* PA0 KEY1：上拉输入 */
    GPIOA->CRL &= ~(0xFU << 0);
    GPIOA->CRL |=  (0x8U << 0);
    GPIOA->BSRR = KEY1_PIN;

    /* PC13 KEY2：上拉输入（CRH bit20~23） */
    GPIOC->CRH &= ~(0xFU << 20);
    GPIOC->CRH |=  (0x8U << 20);
    GPIOC->BSRR = KEY2_PIN;

    /* USART1 波特率：72MHz / 115200 = 625 = 0x271 */
    USART1->BRR = 0x271;
    /* UE(bit13)=1, TE(bit3)=1, RE(bit2)=1, RXNEIE(bit5)=1 */
    USART1->CR1 = (1U << 13) | (1U << 3) | (1U << 2) | (1U << 5);

    /* NVIC 使能 USART1 中断 */
    NVIC->ISER[USART1_IRQn >> 5] = (1U << (USART1_IRQn & 0x1FU));
}

/* ================= 串口接收中断：只写缓冲区 ================= */
void USART1_IRQHandler(void)
{
    uint8_t ch;
    uint16_t next;

    if ((USART1->SR & (1U << 5)) != 0)     /* RXNE */
    {
        ch = (uint8_t)(USART1->DR & 0xFFU);
        next = (s_rx_head + 1U) % RX_BUF_SIZE;
        if (next != s_rx_tail)
        {
            s_rx_buf[s_rx_head] = ch;
            s_rx_head = next;
        }
    }
}

/* ================= 主函数 ================= */
int main(void)
{
    uint8_t ch;
    uint8_t k1_last;
    uint8_t k2_last;
    uint8_t k1;
    uint8_t k2;
    uint8_t last_ch;
    uint8_t has_data;
    uint8_t echo_pending;
    uint16_t idle_cnt;

    Board_Init();

    k1_last = 0;
    k2_last = 0;
    last_ch = 0;
    has_data = 0;
    echo_pending = 0;
    idle_cnt = 0;

    UART_SendStr("\r\nTask 01: USART1 RXNE interrupt echo --- baud 115200.\r\n");
    UART_SendStr("Type a letter & watch it back.\r\n");
    UART_SendStr("KEY1 toggles LED2, KEY2 toggles BEEP (tasks heap).\r\n");

    while (1)
    {
        /* 一次发送只回最后一个字符：输入 123456 回 6，其余丢弃。
         * 回车不再作为命令结束，整次发送（含换行）都算同一条命令，
         * 只在空闲约 0.2s（本次发完）后回最后一个数，不会重复回上一条。 */
        if (s_rx_head != s_rx_tail)
        {
            ch = s_rx_buf[s_rx_tail];
            s_rx_tail = (s_rx_tail + 1U) % RX_BUF_SIZE;

            idle_cnt = 0;              /* 有数据进来，重新开始计空闲时间 */

            if ((ch == '\r') || (ch == '\n'))
            {
                /* 换行直接忽略，不结束、不回显：
                 * 即使一次发送里用回车分成多行，也只回最后一个数 */
            }
            else
            {
                last_ch = ch;          /* 暂存，不断覆盖，最后留下末尾字符 */
                has_data = 1;
            }
        }
        else
        {
            /* 缓冲区空：累计空闲时间，超时后回本次发送的最后一个字符 */
            if (idle_cnt < 100U)
            {
                idle_cnt++;
            }
            if ((has_data != 0) && (idle_cnt >= 20U))   /* 约 0.2s */
            {
                UART_SendByte(last_ch);
                UART_SendByte('\r');
                UART_SendByte('\n');
                has_data = 0;
            }
        }

        /* 按键扫描 */
        k1 = KEY1_DOWN();
        k2 = KEY2_DOWN();

        if ((k1 != 0) && (k1_last == 0))
        {
            LED2_PORT->ODR ^= LED2_PIN;    /* KEY1 -> LED2 翻转 */
        }
        if ((k2 != 0) && (k2_last == 0))
        {
            BEEP_PORT->ODR ^= BEEP_PIN;    /* KEY2 -> BEEP 翻转 */
        }

        k1_last = k1;
        k2_last = k2;

        Delay_ms(10);
    }
}
