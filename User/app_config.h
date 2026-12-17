#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* ============================================================
 * app_config.h —— 公共声明（老师工程里的 app_config.c/.h）
 * ============================================================ */

/* 命令码：投进队列的 uint32_t 值
 *   10 = K1（只切灯）   11 = K2（只切蜂鸣器）
 *   '0'~'7' = 串口字符命令 */
#define CMD_K1              ( 10U )
#define CMD_K2              ( 11U )
/* 内部静默命令：用于灯/蜂鸣器互斥联动，不让对应任务打印多余提示 */
#define CMD_LED_SILENT_OFF  ( 12U )   /* 只灭灯，不打印 */
#define CMD_BEEP_SILENT_OFF ( 13U )   /* 只静音，不打印 */

/* 共享对象（在 app_config.c 中定义，由 AppTaskCreate 创建） */
extern QueueHandle_t     g_ledQueue;     /* 按键/串口 -> LED 任务 */
extern QueueHandle_t     g_beepQueue;    /* 按键/串口 -> 蜂鸣器任务 */
extern SemaphoreHandle_t g_uartMutex;    /* 串口发送互斥量 */

/* 昨天能跑版本的行为标志：上电默认自动轮播 / 自动响停 */
extern volatile uint8_t  g_led_auto;     /* 1=LED 500ms轮播, 0=手动/灭 */
extern volatile uint8_t  g_beep_auto;    /* 1=蜂鸣器 500ms响停, 0=手动 */
extern volatile uint8_t  g_reset_by_nrst;/* 1=本次由 RESET 键(NRST)复位 -> 灯保持灭 */

/* 公共函数 */
void PrintU32(uint32_t v);               /* 整数打印，不用 sprintf */
void Send2Digit(uint8_t v);              /* 两位十进制打印（昨天 DHT11 用） */
void SafePrint(const char *s);           /* 带互斥的串口打印 */
void PrintTaskList(void);                /* 串口发 '?' 打印任务状态 */
void BSP_Init(void);                     /* 统一外设初始化 */
void AppTaskCreate(void *arg);           /* 辅助任务：建五个任务后自杀 */

/* 五个任务入口（各自独立文件） */
void vTaskKey  (void *arg);              /* key_task.c   : K1/K2 按键输入 */
void vTaskLed  (void *arg);              /* led_task.c   : LED 灯控制 + 精准500ms */
void vTaskBeep (void *arg);              /* beep_task.c  : 蜂鸣器 500ms 响停 + K2 */
void vTaskInt  (void *arg);              /* int_task.c   : 中断实验（串口RXNE中断->命令分发） */
void vTaskDht11(void *arg);              /* dht11_task.c : 温湿度串口显示 */

#endif
