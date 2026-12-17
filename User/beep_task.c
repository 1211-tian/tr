#include "app_config.h"
#include "beep.h"

/* ============================================================
 * beep_task.c —— 任务③：蜂鸣器 SOS 节奏
 *
 *   功能：按国际摩尔斯码 SOS（··· --- ···）循环鸣响。
 *   时序单位 t = 150ms（1ms SysTick 滴答，不用硬件定时器）：
 *     短音 dit = 1t，长音 dah = 3t，符号内间隔 = 1t，
 *     字符间间隔 = 3t，一轮报文结束间隔 = 7t。
 *   完整一轮 = 5.1s，之后自动重复。
 *
 *   实现方式：非阻塞「段表 + 状态机」，每 10ms 轮询一次，
 *   用 tick 计时判断当前段是否结束；K2 / 串口命令随时即时响应，
 *   不会被 vTaskDelayUntil 长阻塞卡住。
 *   这正是「滴答时钟替代 delay」：全程 vTaskDelay，无 TIM、无空转。
 *
 *   命令兼容：
 *     K2 / '5' -> 启停 SOS 播放；'6'、'0' -> 停止并静音；'7' -> 恢复 SOS
 * ============================================================ */

/* SOS 段表：{ 电平, 持续ms } —— 9 个符号 + 各自间隔，循环播放 */
#define SOS_UNIT_MS   ( 150U )
typedef struct { uint8_t on; uint16_t ms; } SosSeg;

static const SosSeg s_sos[] = {
    /* --- S：三短 --- */
    { 1, SOS_UNIT_MS },       { 0, SOS_UNIT_MS },        /* dit */
    { 1, SOS_UNIT_MS },       { 0, SOS_UNIT_MS },        /* dit */
    { 1, SOS_UNIT_MS },       { 0, 3U * SOS_UNIT_MS },   /* dit + 字符间隔 */
    /* --- O：三长 --- */
    { 1, 3U * SOS_UNIT_MS },  { 0, SOS_UNIT_MS },        /* dah */
    { 1, 3U * SOS_UNIT_MS },  { 0, SOS_UNIT_MS },        /* dah */
    { 1, 3U * SOS_UNIT_MS },  { 0, 3U * SOS_UNIT_MS },   /* dah + 字符间隔 */
    /* --- S：三短 --- */
    { 1, SOS_UNIT_MS },       { 0, SOS_UNIT_MS },        /* dit */
    { 1, SOS_UNIT_MS },       { 0, SOS_UNIT_MS },        /* dit */
    { 1, SOS_UNIT_MS },       { 0, 7U * SOS_UNIT_MS },   /* dit + 报文间隔 */
};
#define SOS_SEG_N   ( sizeof(s_sos) / sizeof(s_sos[0]) )

/* 进入某一段：设置电平并重置段起始节拍 */
static void SosEnter(uint16_t idx, TickType_t *segStart)
{
    *segStart = xTaskGetTickCount();
    if (s_sos[idx].on) BEEP_On(); else BEEP_Off();
}

void vTaskBeep(void *arg)
{
    uint32_t cmd;
    TickType_t segStart;
    uint16_t seg = 0U;
    (void)arg;

    /* 上电默认静音（g_beep_auto = 0，由 app_config.c 设定）；
     * 蜂鸣器只在收到命令 5/7/K2 后才响，避免颜色命令时误响。 */
    segStart = xTaskGetTickCount();
    if (g_beep_auto) SosEnter(0U, &segStart); else BEEP_Off();

    for (;;)
    {
        /* 每 10ms 非阻塞取命令，即时响应 */
        while (g_beepQueue != NULL &&
               xQueueReceive(g_beepQueue, &cmd, 0U) == pdTRUE)
        {
            switch (cmd)
            {
                case CMD_K2:   /* K2：SOS 播放 / 静音 切换 */
                    g_beep_auto = (uint8_t)(g_beep_auto ? 0U : 1U);
                    if (g_beep_auto)
                    {
                        seg = 0U;
                        SosEnter(seg, &segStart);
                    }
                    else
                    {
                        BEEP_Off();
                    }
                    break;

                case '5':      /* 串口：开始 SOS */
                    g_beep_auto = 1U;
                    seg = 0U;
                    SosEnter(seg, &segStart);
                    break;

                case '6':      /* 串口：只关蜂鸣器 */
                case '0':      /* 全关：停蜂鸣器 */
                case CMD_BEEP_SILENT_OFF:  /* 静默静音（供命令 1~4 联动，不打印） */
                    g_beep_auto = 0U;
                    BEEP_Off();
                    break;

                case '7':      /* 恢复 SOS */
                    g_beep_auto = 1U;
                    seg = 0U;
                    SosEnter(seg, &segStart);
                    break;

                default:
                    break;
            }
        }

        /* SOS 段状态机：当前段到时 -> 切下一段，末段后回到第 0 段 */
        if (g_beep_auto &&
            (xTaskGetTickCount() - segStart) >= pdMS_TO_TICKS(s_sos[seg].ms))
        {
            seg = (uint16_t)((seg + 1U) % SOS_SEG_N);
            SosEnter(seg, &segStart);
        }

        /* 短延时让出 CPU，随时响应新命令 */
        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}
