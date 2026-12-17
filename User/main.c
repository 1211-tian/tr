#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_config.h"

/*
 * ============================================================
 *  main.c —— 主函数入口（FreeRTOS 两级任务架构）
 * ------------------------------------------------------------
 *  main()           : BSP_Init -> 创建主任务 AppTaskCreate -> 启动调度器
 *  AppTaskCreate(主任务): 在临界区创建 5 个子任务后自我删除
 *
 *  五个子任务（由主任务统一管理，FreeRTOS 调度器统一调度）：
 *    ① LED   七色灯 500ms 精准轮播       -> led_task.c    (vTaskLed)
 *    ② BEEP  蜂鸣器 SOS 节奏响停         -> beep_task.c   (vTaskBeep)
 *    ③ K     K1(PA0)/K2(PC13) 按键消抖   -> key_task.c    (vTaskKey)
 *    ④ 中断  串口接收中断 -> 命令队列分发 -> int_task.c    (vTaskInt)
 *    ⑤ DHT11 温湿度采集 + 2 秒上报       -> dht11_task.c  (vTaskDht11)
 *
 *  ★ 所有延时用 vTaskDelay / pdMS_TO_TICKS（SysTick 滴答），
 *    不用硬件定时器、不用裸机空转 delay。
 *  ★ 按键 EXTI 中断用任务通知唤醒按键任务；串口 RXNE 中断
 *    把字符写进环形缓冲，由"中断任务"取出分发。中断 ISR 内
 *    不调用阻塞 API，优先级配置满足 FreeRTOS 要求。
 *
 *  串口 115200-8N1：上电打印任务表，命令 0全关 1红 2蓝 3绿 4黄
 *  5蜂鸣器SOS 6灭 7恢复自动 ?=打印当前任务列表（验证 5 任务在跑）
 * ============================================================
 */

int main(void)
{
    BaseType_t xReturn = pdPASS;
    TaskHandle_t AppTaskCreate_Handle = NULL;

    /* 初始化所有外设 */
    BSP_Init();

    /* 创建主任务：它在临界区里创建其余 5 个子任务，然后自杀 */
    xReturn = xTaskCreate((TaskFunction_t)AppTaskCreate,   /* 任务函数 */
                          (const char *)"AppTaskCreate",   /* 任务名 */
                          (uint16_t)256,                   /* 栈深度 word */
                          (void *)NULL,                    /* 参数 */
                          (UBaseType_t)1,                  /* 优先级 */
                          (TaskHandle_t *)&AppTaskCreate_Handle);

    if (pdPASS == xReturn)
    {
        vTaskStartScheduler();   /* 启动调度器，成功则永不返回 */
    }

    /* 调度器启动失败才会走到这里 */
    for (;;)
    {
    }
}

/* 堆内存不足钩子 */
void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}
