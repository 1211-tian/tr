#include "main.h"

/* RGB ????,??????? */
#define RGB_R_PORT   GPIOB
#define RGB_R_PIN    GPIO_PIN_0
#define RGB_G_PORT   GPIOB
#define RGB_G_PIN    GPIO_PIN_1
#define RGB_B_PORT   GPIOB
#define RGB_B_PIN    GPIO_PIN_5

/* ?? RGB:??????????,???????? */
#define RGB_ON      GPIO_PIN_RESET
#define RGB_OFF     GPIO_PIN_SET

/* ???:??? R G B,1=???? */
static const uint8_t color_table[][3] = {
    {0, 0, 0},   /* ? */
    {1, 0, 0},   /* ? */
    {0, 1, 0},   /* ? */
    {0, 0, 1},   /* ? */
    {1, 1, 0},   /* ? */
    {0, 1, 1},   /* ? */
    {1, 0, 1},   /* ? */
    {1, 1, 1}    /* ? */
};
#define COLOR_COUNT  (sizeof(color_table) / sizeof(color_table[0]))

static uint8_t color_idx = 0;

static void RGB_Set(uint8_t r, uint8_t g, uint8_t b)
{
    HAL_GPIO_WritePin(RGB_R_PORT, RGB_R_PIN, r ? RGB_ON : RGB_OFF);
    HAL_GPIO_WritePin(RGB_G_PORT, RGB_G_PIN, g ? RGB_ON : RGB_OFF);
    HAL_GPIO_WritePin(RGB_B_PORT, RGB_B_PIN, b ? RGB_ON : RGB_OFF);
}

void RGB_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();

    gpio.Pin   = RGB_R_PIN | RGB_G_PIN | RGB_B_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &gpio);

    RGB_Set(0, 0, 0);   /* ???? */
}

/* ???? K1 ????????,?? */
void RGB_NextColor(void)
{
    color_idx++;
    if (color_idx >= COLOR_COUNT)
        color_idx = 0;

    RGB_Set(color_table[color_idx][0],
            color_table[color_idx][1],
            color_table[color_idx][2]);
}
