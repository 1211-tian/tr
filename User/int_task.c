#include "app_config.h"
#include "usart.h"

/* ============================================================
 * int_task.c —— 任务④：中断实验任务（串口接收中断 + 命令分发）
 *
 *   中断链路：USART1 RXNE 中断 -> ISR 只把字符写入环形缓冲
 *             -> 本任务取出 -> ① 原样回显 ② 命令分发到 LED/蜂鸣器队列
 *   ISR 内不调用任何 FreeRTOS API，只做"搬字节"，符合中断优先级要求；
 *   业务逻辑全部放到任务层，用 vTaskDelay 让出 CPU（滴答时钟替代 delay）。
 *
 *   命令表（各功能严格互斥，互不串扰）：
 *     1 -> 只亮红灯   2 -> 只亮蓝灯   3 -> 只亮绿灯   4 -> 只亮黄灯
 *     5 -> 只有蜂鸣器响（同时灭灯）   6 -> 只关蜂鸣器（灯不动）
 *     7 -> 又亮灯(自动轮播)又响(SOS)  0 -> 全部关掉
 *     ? -> 打印任务列表（验证 5 个子任务都在被 FreeRTOS 调度）
 *
 *   回显、DHT11 上报、按键提示共用 g_uartMutex，避免多任务打印串台。
 * ============================================================ */

/* 连续字符合并窗口：一串字符里只认最后一个数字。
 * 收到第一个字节后开始计时，期间到达的字节不断覆盖前一个（末位胜出），
 * 直到连续 BURST_GAP_MS 没有新字节才认定"这一串结束"，
 * 然后只对最后一个字节回显 + 执行。
 *
 * 窗口与字符个数无关：发 "1"、"123"、"1234"、"123456" 都只会显示/执行末位。
 * 窗口取 300ms，覆盖手动逐字符输入（人手敲键间隔一般 < 300ms）。
 * 注意：单字符命令也要等这个静默窗口结束才回显，约 0.3s 延迟，属正常。*/
#define UART_BURST_GAP_MS   ( 300U )

void vTaskInt(void *arg)
{
    uint8_t ch;
    uint8_t last;
    uint32_t cmd;
    (void)arg;

    for (;;)
    {
        if (USART_GetChar(&ch) != 0U)
        {
            /* ---- 串合并：把短时连续到达的字符合并，只留最后一个 ---- */
            last = ch;
            {
                TickType_t lastRx = xTaskGetTickCount();  /* 收到末字节的时刻 */
                for (;;)
                {
                    uint8_t nxt;
                    if (USART_GetChar(&nxt) != 0U)
                    {
                        last  = nxt;                       /* 后到的覆盖，末位胜出 */
                        lastRx = xTaskGetTickCount();      /* 有新字节，窗口顺延 */
                    }
                    else if ((xTaskGetTickCount() - lastRx) >= pdMS_TO_TICKS(UART_BURST_GAP_MS))
                    {
                        break;                             /* 30ms 无新字节 -> 串结束 */
                    }
                    else
                    {
                        vTaskDelay(pdMS_TO_TICKS(2U));
                    }
                }
            }
            ch = last;

            /* ① 只回显最后一个字符（带互斥保护） */
            xSemaphoreTake(g_uartMutex, portMAX_DELAY);
            USART_SendChar(ch);
            xSemaphoreGive(g_uartMutex);

            /* ② '?' 自检：列出 FreeRTOS 当前管理的全部任务 */
            if (ch == (uint8_t)'?')
            {
                PrintTaskList();
                continue;
            }

            /* ③ 命令分发：严格互斥，各管各的，绝不串扰 */
            cmd = (uint32_t)ch;
            switch (ch)
            {
                /* 1~4：只亮对应颜色灯，同时静默关闭蜂鸣器 */
                case '1':
                case '2':
                case '3':
                case '4':
                {
                    uint32_t off = CMD_BEEP_SILENT_OFF;
                    (void)xQueueSend(g_ledQueue,  &cmd, 0U);
                    (void)xQueueSend(g_beepQueue, &off, 0U);
                    break;
                }

                /* 5：只有蜂鸣器响 —— 先静默灭灯，再开 SOS */
                case '5':
                {
                    uint32_t off = CMD_LED_SILENT_OFF;
                    (void)xQueueSend(g_ledQueue,  &off, 0U);
                    (void)xQueueSend(g_beepQueue, &cmd, 0U);
                    break;
                }

                /* 6：只关蜂鸣器，灯保持原样不动 */
                case '6':
                    (void)xQueueSend(g_beepQueue, &cmd, 0U);
                    break;

                /* 7：又亮灯（自动轮播）又响（SOS），两个都发 */
                case '7':
                    (void)xQueueSend(g_ledQueue,  &cmd, 0U);
                    (void)xQueueSend(g_beepQueue, &cmd, 0U);
                    break;

                /* 0：全部关掉 */
                case '0':
                {
                    uint32_t off = CMD_LED_SILENT_OFF;
                    (void)xQueueSend(g_ledQueue,  &off, 0U);
                    (void)xQueueSend(g_beepQueue, &cmd, 0U);
                    break;
                }

                default:
                    break;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}
