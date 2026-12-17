#include "app_config.h"
#include "key.h"

/* ============================================================
 * key_task.c —— 任务①：K1/K2 按键输入
 *   EXTI 双边沿中断 -> 任务通知 -> 本任务 8ms 消抖 -> 下降沿判断
 *   K1(PA0)  -> 投 CMD_K1 到 LED 队列（只控灯，不碰蜂鸣器）
 *   K2(PC13) -> 投 CMD_K2 到蜂鸣器队列（只控声，不碰灯）
 *   note: K1 / K2 / 板载 RESET 是三个不同的键；RESET 为硬件复位，不由本任务控制
 *
 *   硬件：野火指南者按键按下=低电平(0)，内部上拉。
 *   滴答时钟替代 delay：消抖用 vTaskDelay(pdMS_TO_TICKS(8))，
 *   不再用裸机空转延时。
 * ============================================================ */

static uint8_t s_prev_k1 = 1U;   /* 上一次电平，用于检测下降沿 */
static uint8_t s_prev_k2 = 1U;

void vTaskKey(void *arg)
{
    uint32_t cmd;
    uint8_t cur;
    (void)arg;

    /* 把本任务句柄绑定给按键 ISR，ISr 用任务通知唤醒 */
    KEY_BindTask(xTaskGetCurrentTaskHandle());

    /* 以初始化后的真实电平作为上一次状态 */
    s_prev_k1 = KEY_Read(1U);
    s_prev_k2 = KEY_Read(2U);

    for (;;)
    {
        /* 等 EXTI 通知；超时 100ms 也轮询一次，双保险防漏 */
        (void)xTaskNotifyWait(0U, 0xFFFFFFFFUL, NULL, pdMS_TO_TICKS(100U));

        /* ---- K1：只控制灯 ---- */
        cur = KEY_Read(1U);
        if (cur != s_prev_k1)
        {
            vTaskDelay(pdMS_TO_TICKS(8U));           /* 滴答消抖 */
            if (KEY_Read(1U) == cur)                 /* 确认稳定 */
            {
                if (cur == 0U && s_prev_k1 == 1U)    /* 下降沿=按下 */
                {
                    cmd = CMD_K1;
                    (void)xQueueSend(g_ledQueue, &cmd, 0U);
                }
                s_prev_k1 = cur;
            }
        }

        /* ---- K2：只控制蜂鸣器 ---- */
        cur = KEY_Read(2U);
        if (cur != s_prev_k2)
        {
            vTaskDelay(pdMS_TO_TICKS(8U));
            if (KEY_Read(2U) == cur)
            {
                if (cur == 0U && s_prev_k2 == 1U)    /* 下降沿=按下 */
                {
                    cmd = CMD_K2;
                    (void)xQueueSend(g_beepQueue, &cmd, 0U);
                }
                s_prev_k2 = cur;
            }
        }
    }
}
