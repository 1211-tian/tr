#include "stm32f10x.h"
#include "systick.h"
#include "rgb.h"
#include "beep.h"
#include "key.h"
#include "usart.h"

/*
 * ============================================================
 * 任务一：SysTick 精准 500ms（自动模式）
 *   SysTick 每 1ms 中断，主循环用 now - last >= 500 判断到点，
 *   到点后 last += 500 推进，事件严格落在 500ms 整数倍，无累积漂移。
 *
 * 任务二：USART1(PA9/PA10, 115200) 上位机命令控制
 *   0 = 全关（灯灭 + 蜂鸣器灭，停自动）
 *   1 = 红灯   2 = 蓝灯   3 = 绿灯   4 = 黄灯（手动点灯，停自动）
 *   5 = 蜂鸣器响   6 = 蜂鸣器灭
 *   7 = 恢复自动模式（灯 500ms 换色 + 蜂鸣器 500ms 响停）
 *   任何点控命令(0~6)都会退出自动模式，7 重新进入。
 * ============================================================
 */

#define PERIOD_MS   500U      /* 精准 500ms 周期 */

static volatile uint8_t  s_auto_mode = 1;   /* 1=自动轮播模式，0=串口手动模式 */
static          uint32_t s_rgb_last  = 0;   /* 上次换色时刻 */
static          uint32_t s_beep_last = 0;   /* 上次响停翻转时刻 */

/* 进入手动模式的公共处理：关掉自动、停下当前动作 */
static void EnterManualMode(void)
{
    s_auto_mode = 0;
    BEEP_Off();   /* 关键：点灯等命令先把蜂鸣器关掉，避免它卡在上电自动模式时的“响”状态 */
}

/* 解析串口命令 */
static void Command_Process(uint8_t ch)
{
    switch (ch)
    {
        case '0':                       /* 全关 */
            EnterManualMode();
            RGB_Off();
            BEEP_Off();
            break;
        case '1':                       /* 红灯 */
            EnterManualMode();
            RGB_Color(0);
            break;
        case '2':                       /* 蓝灯 */
            EnterManualMode();
            RGB_Color(2);
            break;
        case '3':                       /* 绿灯 */
            EnterManualMode();
            RGB_Color(1);
            break;
        case '4':                       /* 黄灯 */
            EnterManualMode();
            RGB_Color(3);
            break;
        case '5':                       /* 蜂鸣器响 */
            EnterManualMode();
            BEEP_On();
            break;
        case '6':                       /* 蜂鸣器灭 */
            EnterManualMode();
            BEEP_Off();
            break;
        case '7':                       /* 恢复自动模式 */
            s_auto_mode = 1;
            s_rgb_last  = SysTick_GetTick();   /* 从此刻重新计 500ms */
            s_beep_last = SysTick_GetTick();
            break;
        default:
            break;                       /* 其他字符忽略 */
    }
}

/* K1：在自动/手动之间切换（保留按键交互） */
static void KEY1_Handler(void)
{
    s_auto_mode = !s_auto_mode;
    if (s_auto_mode)
    {
        s_rgb_last  = SysTick_GetTick();
        s_beep_last = SysTick_GetTick();
    }
    else
    {
        RGB_Off();
        BEEP_Off();
    }
}

/* K2：手动开关蜂鸣器（不影响灯的自动轮播模式标志） */
static void KEY2_Handler(void)
{
    static uint8_t beep_on = 0;
    beep_on = !beep_on;
    if (beep_on) BEEP_On();
    else         BEEP_Off();
}

int main(void)
{
    uint32_t now;
    uint8_t  ch;

    SysTick_Init();          /* 启动 1ms 精准时基 */

    RGB_Init();
    BEEP_Init();
    KEY_Init();
    USART1_Init();           /* 串口命令接收 */
    KEY_SetCallback(1, KEY1_Handler);
    KEY_SetCallback(2, KEY2_Handler);

    s_rgb_last  = SysTick_GetTick();
    s_beep_last = SysTick_GetTick();

    while (1)
    {
        now = SysTick_GetTick();

        /* 任务二：取串口命令并解析 */
        if (USART_GetChar(&ch))
        {
            Command_Process(ch);
        }

        /* 任务一：仅自动模式下生效，SysTick 精准 500ms */
        if (s_auto_mode)
        {
            /* 七色灯：每精准 500ms 换一色 */
            if (now - s_rgb_last >= PERIOD_MS)
            {
                s_rgb_last += PERIOD_MS;
                RGB_NextColor();
            }

            /* 蜂鸣器：每精准 500ms 响/停翻转（响 500 + 停 500） */
            if (now - s_beep_last >= PERIOD_MS)
            {
                s_beep_last += PERIOD_MS;
                BEEP_Toggle();
            }
        }
    }
}
