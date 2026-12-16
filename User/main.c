#include "stm32f10x.h"
#include "systick.h"
#include "rgb.h"
#include "beep.h"
#include "key.h"
#include "usart.h"
#include "delay.h"

/*
 * ============================================================
 * 完整功能版 = 你的原有作业 + DHT11 温湿度上报
 *
 * 任务一：SysTick 精准 500ms，RGB 七色轮播 + 蜂鸣器响停
 * 任务二：USART1(PA9/PA10,115200) 串口命令
 *         0=全关 1=红灯 2=蓝灯 3=绿灯 4=黄灯
 *         5=蜂鸣器响 6=蜂鸣器灭 7=恢复自动模式
 * 新增  ：DHT11 温湿度每 2 秒上报串口助手
 *         上电自动扫描数据脚，找到后固定使用（兼容任意接线）
 * ============================================================
 */

#define PERIOD_MS        500U
#define DHT11_REPORT_MS  2000U

/* ---------- DHT11 引脚扫描（沿用已验证可用的诊断逻辑）---------- */
typedef struct {
    GPIO_TypeDef *gpio;
    uint8_t  pin;
    const char *name;
} PinItem;

static const PinItem PINS[] = {
    {GPIOE, 6, "PE6"}, {GPIOE, 5, "PE5"}, {GPIOE, 4, "PE4"}, {GPIOE, 3, "PE3"}, {GPIOE, 2, "PE2"},
    {GPIOA, 1, "PA1"}, {GPIOA, 2, "PA2"}, {GPIOA, 3, "PA3"},
    {GPIOA, 4, "PA4"}, {GPIOA, 5, "PA5"}, {GPIOA, 6, "PA6"}, {GPIOA, 7, "PA7"},
    {GPIOB, 0, "PB0"}, {GPIOB, 1, "PB1"}, {GPIOB, 5, "PB5"},
    {GPIOC, 0, "PC0"}, {GPIOC, 1, "PC1"}, {GPIOC, 4, "PC4"}, {GPIOC, 5, "PC5"},
};
#define PIN_COUNT ((uint32_t)(sizeof(PINS) / sizeof(PINS[0])))

static int8_t s_dht_pin = -1;      /* 找到的传感器脚索引，-1=未找到 */

static void PinMode(GPIO_TypeDef *g, uint8_t pin, uint32_t cfg)
{
    if (pin < 8U) { g->CRL &= ~(0xFU << (pin * 4U)); g->CRL |= (cfg << (pin * 4U)); }
    else          { g->CRH &= ~(0xFU << ((pin - 8U) * 4U)); g->CRH |= (cfg << ((pin - 8U) * 4U)); }
}
static void PinLow(GPIO_TypeDef *g, uint8_t pin)  { g->BSRR = (1U << (pin + 16U)); }
static void PinHigh(GPIO_TypeDef *g, uint8_t pin) { g->BSRR = (1U << pin); }
static uint8_t PinRead(GPIO_TypeDef *g, uint8_t pin) { return (g->IDR & (1U << pin)) ? 1U : 0U; }

static void SendU32(uint32_t v)
{
    char b[12];
    uint8_t i = 0;
    if (v == 0) { USART_SendChar('0'); return; }
    while (v > 0) { b[i++] = (char)('0' + (v % 10U)); v /= 10U; }
    while (i > 0) { USART_SendChar(b[--i]); }
}

static uint8_t Probe(GPIO_TypeDef *g, uint8_t pin, uint32_t *fall, uint32_t *low)
{
    uint32_t t;
    PinMode(g, pin, 0x3U);        /* 推挽输出 */
    PinLow(g, pin);
    Delay_us(20000);              /* 拉低 20ms 起始信号 */
    PinHigh(g, pin);
    PinMode(g, pin, 0x8U);        /* 上拉输入 */
    g->ODR |= (1U << pin);
    Delay_us(35);

    __disable_irq();
    t = 0;
    while (PinRead(g, pin) == 1 && t < 1200U) { Delay_us(1); t++; }
    if (t >= 1200U) { __enable_irq(); return 0; }
    *fall = t;
    t = 0;
    while (PinRead(g, pin) == 0 && t < 1200U) { Delay_us(1); t++; }
    __enable_irq();
    *low = t;
    return (t > 20U && t < 300U) ? 1U : 0U;
}

/* 上电扫描一次，找到传感器脚并记住 */
static void DHT11_FindPin(void)
{
    uint32_t i, fall, low;
    USART_SendString("DHT11 scanning...\r\n");
    for (i = 0; i < PIN_COUNT; i++)
    {
        PinMode(PINS[i].gpio, PINS[i].pin, 0x8U);
        PINS[i].gpio->ODR |= (1U << PINS[i].pin);
        if (Probe(PINS[i].gpio, PINS[i].pin, &fall, &low))
        {
            s_dht_pin = (int8_t)i;
            USART_SendString("DHT11 on "); USART_SendString(PINS[i].name); USART_SendString("\r\n");
            return;
        }
        Delay_us(100000);
    }
    USART_SendString("DHT11: no sensor response\r\n");
}

/* 用已找到的脚读 5 字节，成功返回 0 */
static uint8_t DHT11_ReadBytes(uint8_t *buf)
{
    GPIO_TypeDef *g = PINS[s_dht_pin].gpio;
    uint8_t pin = PINS[s_dht_pin].pin;
    uint8_t i, b, k;
    uint32_t t;

    PinMode(g, pin, 0x3U); PinLow(g, pin);
    Delay_us(20000);
    PinHigh(g, pin); PinMode(g, pin, 0x8U); g->ODR |= (1U << pin);
    Delay_us(35);

    __disable_irq();
    t = 0; while (PinRead(g, pin) == 1 && t < 1200U) { Delay_us(1); t++; }
    t = 0; while (PinRead(g, pin) == 0 && t < 1200U) { Delay_us(1); t++; }
    t = 0; while (PinRead(g, pin) == 1 && t < 1200U) { Delay_us(1); t++; }

    for (i = 0; i < 5U; i++)
    {
        b = 0;
        for (k = 0; k < 8U; k++)
        {
            t = 0; while (PinRead(g, pin) == 0 && t < 1200U) { Delay_us(1); t++; }
            Delay_us(40);
            b <<= 1;
            if (PinRead(g, pin)) b |= 1;
            t = 0; while (PinRead(g, pin) == 1 && t < 1200U) { Delay_us(1); t++; }
        }
        buf[i] = b;
    }
    __enable_irq();
    return (buf[4] == (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3])) ? 0U : 4U;
}

/* 每 2 秒读一次温湿度并上报 */
static void DHT11_Report(void)
{
    uint8_t buf[5];
    uint8_t ret;
    if (s_dht_pin < 0) return;                 /* 没找到传感器就不上报 */
    Delay_us(500000);
    ret = DHT11_ReadBytes(buf);
    if (ret == 0U)
    {
        USART_SendString("Temp:"); SendU32(buf[2]); USART_SendChar('.'); SendU32(buf[3]);
        USART_SendString("C  Humi:"); SendU32(buf[0]); USART_SendChar('.'); SendU32(buf[1]);
        USART_SendString("%RH\r\n");
    }
    else
    {
        USART_SendString("DHT11 error:"); SendU32(ret); USART_SendString("\r\n");
    }
}

/* ---------- 原有任务一 / 任务二逻辑（完整保留）---------- */
static volatile uint8_t  s_auto_mode = 1;
static          uint32_t s_rgb_last  = 0;
static          uint32_t s_beep_last = 0;
static          uint32_t s_dht_last  = 0;

static void EnterManualMode(void)
{
    s_auto_mode = 0;
    BEEP_Off();
}

static void Command_Process(uint8_t ch)
{
    switch (ch)
    {
        case '0': EnterManualMode(); RGB_Off();    BEEP_Off();   break;  /* 全关 */
        case '1': EnterManualMode(); RGB_Color(0); break;              /* 红灯 */
        case '2': EnterManualMode(); RGB_Color(2); break;              /* 蓝灯 */
        case '3': EnterManualMode(); RGB_Color(1); break;              /* 绿灯 */
        case '4': EnterManualMode(); RGB_Color(3); break;              /* 黄灯 */
        case '5': EnterManualMode(); BEEP_On();    break;              /* 蜂鸣器响 */
        case '6': EnterManualMode(); BEEP_Off();   break;              /* 蜂鸣器灭 */
        case '7':                                                       /* 恢复自动 */
            s_auto_mode = 1;
            s_rgb_last  = SysTick_GetTick();
            s_beep_last = SysTick_GetTick();
            break;
        default: break;
    }
}

static void KEY1_Handler(void)
{
    s_auto_mode = !s_auto_mode;
    if (s_auto_mode) { s_rgb_last = SysTick_GetTick(); s_beep_last = SysTick_GetTick(); }
    else             { RGB_Off(); BEEP_Off(); }
}

static void KEY2_Handler(void)
{
    static uint8_t beep_on = 0;
    beep_on = !beep_on;
    if (beep_on) BEEP_On(); else BEEP_Off();
}

int main(void)
{
    uint32_t now;
    uint8_t  ch;

    SysTick_Init();          /* 1ms 精准时基 */

    USART1_Init();
    Delay_Init();
    RCC->APB2ENR |= (1U << 2U) | (1U << 3U) | (1U << 4U) | (1U << 6U);  /* GPIOA~E 时钟 */

    /* 上电先扫描 DHT11 数据脚（此时灯未初始化，扫描不会干扰灯） */
    DHT11_FindPin();

    /* 原有外设初始化 */
    RGB_Init();
    BEEP_Init();
    KEY_Init();
    KEY_SetCallback(1, KEY1_Handler);
    KEY_SetCallback(2, KEY2_Handler);

    s_rgb_last  = SysTick_GetTick();
    s_beep_last = SysTick_GetTick();
    s_dht_last  = SysTick_GetTick();

    USART_SendString("Ready\r\n");

    while (1)
    {
        now = SysTick_GetTick();

        /* 任务二：串口命令 */
        if (USART_GetChar(&ch)) { Command_Process(ch); }

        /* 任务一：自动模式 500ms 灯 + 蜂鸣器 */
        if (s_auto_mode)
        {
            if (now - s_rgb_last >= PERIOD_MS)  { s_rgb_last  += PERIOD_MS; RGB_NextColor(); }
            if (now - s_beep_last >= PERIOD_MS) { s_beep_last += PERIOD_MS; BEEP_Toggle(); }
        }

        /* 新增：每 2 秒上报温湿度 */
        if (now - s_dht_last >= DHT11_REPORT_MS)
        {
            s_dht_last += DHT11_REPORT_MS;
            DHT11_Report();
        }
    }
}
