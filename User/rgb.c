#include "rgb.h"

/* 七种颜色：R、G、B、RG、RB、GB、RGB */
static const uint8_t color[7][3] = {
    {1,0,0}, {0,1,0}, {0,0,1}, {1,1,0},
    {1,0,1}, {0,1,1}, {1,1,1}
};
static uint8_t index = 0;   /* 当前颜色序号 */

/* 自动闪状态 */
static volatile uint8_t auto_blink_on = 0;   /* 自动闪开关 */
static volatile uint16_t blink_ms = 0;       /* 毫秒计数 */
#define BLINK_PERIOD_MS   500U                /* 每 0.5 秒换一次色 */

void RGB_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    /* PB0/PB1/PB5 推挽输出 50MHz：CNF=00, MODE=11 */
    GPIOB->CRL &= ~((0xFU << (0 * 4)) | (0xFU << (1 * 4)));
    GPIOB->CRL |=  ((0x3U << (0 * 4)) | (0x3U << (1 * 4)));
    /* PB5 在 CRH 的位 0~3 */
    GPIOB->CRH &= ~(0xFU << 0);
    GPIOB->CRH |=  (0x3U << 0);
    /* 低电平点亮，上电显示第一种颜色 */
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

/* K1 每按一次：开/关自动闪 */
void RGB_AutoBlink_Toggle(void)
{
    auto_blink_on ^= 1;
    blink_ms = 0;   /* 重新开始计时 */
}

/* 由 SysTick 中断每 1ms 调用一次，累计到 500ms 换色 */
void RGB_BlinkTick(void)
{
    if (!auto_blink_on)
        return;

    if (++blink_ms >= BLINK_PERIOD_MS)
    {
        blink_ms = 0;
        RGB_NextColor();
    }
}
