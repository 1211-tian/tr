#include "app_config.h"
#include "rgb.h"

/* ============================================================
 * led_task.c —— 任务②：七色灯 500ms 自动轮播（静默版）
 *
 *   上电默认：无条件自动轮播 红->绿->蓝->黄->紫->青->白，每 500ms 一色。
 *   本任务不向串口打印任何内容 —— 串口只留给温湿度输出（用户要求）。
 *
 *   命令（来自 g_ledQueue，由 K1 按键 / 串口任务投递）：
 *     CMD_K1 -> AUTO <-> OFF 切换（只控灯，不碰蜂鸣器）
 *     '1'~'4' -> 稳定显示 红/蓝/绿/黄，直到下一条命令（不自动跳回）
 *     '7'     -> 恢复自动轮播
 *     '0'     -> 全灭
 *     CMD_LED_SILENT_OFF -> 静默灭灯（供串口命令 5/0 联动）
 *
 *   启动时清空队列残留，避免上电杂散字节误触发。
 *   上电默认自动轮播（灯会一直闪）；一旦串口指定颜色则稳定保持该色。
 * ============================================================ */

typedef enum {
    LED_ST_AUTO = 0,
    LED_ST_MANUAL,
    LED_ST_OFF
} LedState;

/* 命令 -> 颜色序号：1红(0) 2蓝(2) 3绿(1) 4黄(3) */
static uint8_t LedColorFromCmd(uint32_t cmd)
{
    switch (cmd)
    {
        case '1': return 0U;   /* 红 */
        case '2': return 2U;   /* 蓝 */
        case '3': return 1U;   /* 绿 */
        case '4': return 3U;   /* 黄 */
        default:  return 0U;
    }
}

/* 进入某状态时执行一次的动作（静默，不打印） */
static void LedEnter(LedState st, TickType_t *lastColor)
{
    switch (st)
    {
        case LED_ST_AUTO:
            *lastColor = xTaskGetTickCount();   /* 重新计 500ms */
            RGB_Color(0U);                      /* 从红色开始新一轮 */
            break;
        case LED_ST_OFF:
            RGB_Off();
            break;
        case LED_ST_MANUAL:
        default:
            break;
    }
}

void vTaskLed(void *arg)
{
    uint32_t cmd;
    TickType_t lastColor;
    LedState state = LED_ST_AUTO;
    (void)arg;

    /* 关键修复：清掉队列里可能残留的上电杂散命令，避免误进手动/关闭 */
    if (g_ledQueue != NULL)
    {
        while (xQueueReceive(g_ledQueue, &cmd, 0U) == pdTRUE)
        {
        }
    }

    lastColor = xTaskGetTickCount();
    /* 初始状态由 BSP_Init 的复位源判断决定：
     * 冷上电 -> AUTO 轮播；RESET 键复位 -> OFF 灭灯（不再自动亮起）。
     * 用户之后可按 K1 或发串口 7 恢复轮播。 */
    if (g_reset_by_nrst != 0U)
        state = LED_ST_OFF;
    else
        state = LED_ST_AUTO;
    LedEnter(state, &lastColor);

    for (;;)
    {
        LedState next;

        /* ---- 事件处理：非阻塞取命令，即时响应 ---- */
        while (g_ledQueue != NULL &&
               xQueueReceive(g_ledQueue, &cmd, 0U) == pdTRUE)
        {
            next = state;
            switch (cmd)
            {
                case CMD_K1:   /* K1：只切灯，AUTO <-> OFF */
                    next = (state == LED_ST_AUTO) ? LED_ST_OFF : LED_ST_AUTO;
                    break;

                case '0':      /* 全灭（串口 0：全部关掉） */
                case CMD_LED_SILENT_OFF:  /* 静默灭灯（供命令 5 联动） */
                    next = LED_ST_OFF;
                    break;

                case '1':      /* 稳定指定颜色，直到下一条命令 */
                case '2':
                case '3':
                case '4':
                {
                    uint8_t ci = LedColorFromCmd(cmd);
                    next = LED_ST_MANUAL;
                    RGB_Color(ci);
                    break;
                }

                case '7':      /* 立即恢复自动轮播 */
                    next = LED_ST_AUTO;
                    break;

                default:
                    break;
            }

            if (next != state)
            {
                state = next;
                LedEnter(state, &lastColor);
            }
        }

        /* ---- 状态动作 ---- */
        switch (state)
        {
            case LED_ST_AUTO:
                g_led_auto = 1U;
                if ((xTaskGetTickCount() - lastColor) >= pdMS_TO_TICKS(500U))
                {
                    lastColor = xTaskGetTickCount();
                    RGB_NextColor();                       /* 红绿蓝黄紫青白 */
                }
                break;

            case LED_ST_MANUAL:
                g_led_auto = 0U;   /* 稳定保持指定颜色，不自动跳回轮播 */
                break;

            case LED_ST_OFF:
            default:
                g_led_auto = 0U;
                break;
        }

        /* 短延时让出 CPU：滴答时钟替代 delay */
        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}
