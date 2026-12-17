#include "app_config.h"
#include "rgb.h"
#include "beep.h"
#include "key.h"
#include "usart.h"
#include "dht11.h"

/* ============================================================
 * 共享对象定义
 * ============================================================ */
QueueHandle_t     g_ledQueue   = NULL;
QueueHandle_t     g_beepQueue  = NULL;
SemaphoreHandle_t g_uartMutex  = NULL;

/* 昨天能跑版本的行为标志 */
volatile uint8_t g_led_auto  = 1U;   /* 上电：LED 500ms 自动轮播（BSP_Init 会按复位源修正） */
volatile uint8_t g_beep_auto = 0U;   /* 上电：蜂鸣器静音（响不响由串口命令 5/6/7 控制，避免误响） */

/* 复位源标志：1=本次由 NRST 引脚(RESET 键)复位 -> 灯保持灭，不再自动轮播 */
volatile uint8_t g_reset_by_nrst = 0U;

/* ---------- 整数打印（不用 sprintf，省栈） ---------- */
void PrintU32(uint32_t v)
{
    char b[12];
    uint8_t i = 0U;
    if (v == 0U) { USART_SendChar('0'); return; }
    while (v > 0U) { b[i++] = (char)('0' + (v % 10U)); v /= 10U; }
    while (i > 0U) USART_SendChar(b[--i]);
}

/* ---------- 两位十进制打印：昨天 DHT11 上报用的格式 ---------- */
void Send2Digit(uint8_t v)
{
    USART_SendChar((uint8_t)('0' + (v / 10U)));
    USART_SendChar((uint8_t)('0' + (v % 10U)));
}

/* ---------- 带互斥保护的字符串打印 ---------- */
void SafePrint(const char *s)
{
    if (g_uartMutex != NULL)
    {
        xSemaphoreTake(g_uartMutex, portMAX_DELAY);
        USART_SendString(s);
        xSemaphoreGive(g_uartMutex);
    }
    else
    {
        USART_SendString(s);
    }
}

/* ---------- 任务自检：打印 RTOS 当前管理的全部任务状态 ---------- */
void PrintTaskList(void)
{
    /* 放静态区，避免占用 UART 任务仅 512B 的栈（按 '?' 时防溢出） */
    static TaskStatus_t statuses[10];
    UBaseType_t n, i, got;
    const char *st;

    n = uxTaskGetNumberOfTasks();
    if (n > (UBaseType_t)(sizeof(statuses) / sizeof(statuses[0])))
        n = (UBaseType_t)(sizeof(statuses) / sizeof(statuses[0]));
    got = uxTaskGetSystemState(statuses, n, NULL);

    xSemaphoreTake(g_uartMutex, portMAX_DELAY);
    USART_SendString("\r\n--- Task List (");
    PrintU32((uint32_t)got);
    USART_SendString(" tasks) ---\r\n");
    for (i = 0U; i < got; i++)
    {
        switch (statuses[i].eCurrentState)
        {
            case eRunning:   st = "RUN";   break;
            case eReady:     st = "READY"; break;
            case eBlocked:   st = "BLOCK"; break;
            case eSuspended: st = "SUSP";  break;
            case eDeleted:   st = "DEL";   break;
            default:         st = "?";     break;
        }
        USART_SendString(statuses[i].pcTaskName);
        USART_SendString(" | ");
        USART_SendString(st);
        USART_SendString(" | P");
        PrintU32((uint32_t)statuses[i].uxCurrentPriority);
        USART_SendString(" | STK ");
        PrintU32((uint32_t)statuses[i].usStackHighWaterMark);
        USART_SendString("\r\n");
    }
    USART_SendString("------------------------\r\n");
    xSemaphoreGive(g_uartMutex);
}

/* ============================================================
 * BSP_Init —— 统一外设初始化（对应老师的 BSP_Init）
 * ============================================================ */
void BSP_Init(void)
{
    USART1_Init();          /* USART1 115200，中断接收 */
    RGB_Init();             /* PB5/PB0/PB1 七色灯 */
    BEEP_Init();            /* PA8 蜂鸣器，上电默认灭 */
    KEY_Init();             /* PA0=K1, PC13=K2，EXTI 中断 */
    DHT11_Init();           /* PE6 温湿度传感器（与昨天同一份驱动） */

    /* ---- 复位源判断：区分"冷上电"与"RESET 键(NRST)复位" ----
     * RESET 键直接拉低 NRST 引脚 -> 芯片硬复位，程序总是从头跑。
     * 冷上电(POR) 时灯应轮播；按 RESET 后灯应保持灭（用户要求）。
     * RCC_CSR 的 PINRSTF 置位表示上次复位来自 NRST 引脚。 */
    if ((RCC->CSR & RCC_CSR_PINRSTF) != 0U)
    {
        g_reset_by_nrst = 1U;   /* RESET 键复位 -> 灯不自动轮播 */
        g_led_auto      = 0U;
        RGB_Off();              /* 立即灭灯，避免先亮一下 */
    }
    else
    {
        g_reset_by_nrst = 0U;   /* 冷上电 -> 灯正常轮播 */
        g_led_auto      = 1U;
    }
    /* 清除复位标志，供下次复位正确判断（RCC_CSR_RMVF 写 1 清零） */
    RCC->CSR |= RCC_CSR_RMVF;

    /* 串口只输出温湿度：上电不打印任何自检/命令提示（用户要求） */
}

/* ============================================================
 * AppTaskCreate —— 辅助任务（老师投影里的“中间那部分”）
 *   在临界区里创建其余 5 个任务，然后自杀。
 * ============================================================ */
void AppTaskCreate(void *arg)
{
    (void)arg;

    taskENTER_CRITICAL();

    /* 先建通信对象 */
    g_uartMutex = xSemaphoreCreateMutex();
    g_ledQueue  = xQueueCreate(8U, sizeof(uint32_t));
    g_beepQueue = xQueueCreate(8U, sizeof(uint32_t));

    /* 再建五个任务 */
    xTaskCreate(vTaskKey,   "KEY",   128U, NULL, 4U, NULL);
    xTaskCreate(vTaskLed,   "LED",   160U, NULL, 3U, NULL);
    xTaskCreate(vTaskBeep,  "BEEP",  160U, NULL, 3U, NULL);
    xTaskCreate(vTaskInt,   "INT",   160U, NULL, 2U, NULL);
    xTaskCreate(vTaskDht11, "DHT11", 192U, NULL, 2U, NULL);

    taskEXIT_CRITICAL();

    vTaskDelete(NULL);      /* 自杀：五个任务交给调度器 */
}
