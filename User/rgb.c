#include "rgb.h"

/* 引脚：PB5=R, PB0=G, PB1=B */
#define RGB_R_PIN   GPIO_Pin_5
#define RGB_G_PIN   GPIO_Pin_0
#define RGB_B_PIN   GPIO_Pin_1

/* 七种颜色：R、G、B、RG、RB、GB、RGB */
static const uint8_t color[7][3] = {
    {1,0,0}, {0,1,0}, {0,0,1}, {1,1,0},
    {1,0,1}, {0,1,1}, {1,1,1}
};
static uint8_t index = 0;   /* 当前颜色序号 */

void RGB_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    gpio.GPIO_Pin   = RGB_R_PIN | RGB_G_PIN | RGB_B_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpio);

    index = 0;
    RGB_Set(color[index][0], color[index][1], color[index][2]);
}

/* 共阳低电平点亮：亮=BRR 拉低，灭=BSRR 拉高 */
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

/* 指定颜色：idx 0红 1绿 2蓝 3黄 4紫 5青 6白，越界按红色处理 */
void RGB_Color(uint8_t idx)
{
    if (idx >= 7)
        idx = 0;
    index = idx;
    RGB_Set(color[index][0], color[index][1], color[index][2]);
}
