#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ============================================================
 * FreeRTOSConfig.h  —  STM32F103ZE / Cortex-M3 / Keil AC5
 * FreeRTOS Kernel V11.3.3
 *
 * 目标：用 RTOS 的 1ms SysTick 节拍管理 5 个子任务。
 * 关键点：
 *   1) configTICK_RATE_HZ = 1000 -> 1ms tick，vTaskDelay(1) 即 1ms
 *   2) configTICK_TYPE_WIDTH_IN_BITS 是 V11 新增的强制项，必须定义
 *   3) 下面三个 #define 把内核中断函数映射到启动文件的向量名，
 *      从而接管 SysTick / SVC / PendSV（同时又避免改名改动 port.c）
 * ============================================================ */

/* 让 FreeRTOS.h / portmacro.h 能拿到系统时钟 */
#define configCPU_CLOCK_HZ              ( 72000000UL )
#define configSYSTICK_CLOCK_HZ          ( 72000000UL )

#define configUSE_PREEMPTION            1
#define configUSE_TIME_SLICING          1
#define configUSE_IDLE_HOOK             0
#define configUSE_TICK_HOOK             0
#define configTICK_RATE_HZ              ( 1000U )       /* 1ms 节拍 */

#define configMAX_PRIORITIES            ( 7 )
#define configMINIMAL_STACK_SIZE        ( (uint16_t) 128 )  /* 单位：word，128*4=512B */
#define configMAX_TASK_NAME_LEN         ( 16 )
/* V11 起用 configTICK_TYPE_WIDTH_IN_BITS 取代旧的 configUSE_16_BIT_TICKS，
 * 两者不能同时定义，故此处不再定义 configUSE_16_BIT_TICKS */
#define configIDLE_SHOULD_YIELD         1

/* V11 新增且强制：tick 用 32 位宽度 */
#define configTICK_TYPE_WIDTH_IN_BITS   TICK_TYPE_WIDTH_32_BITS

/* 内存分配：动态 heap_4，64KB RAM 中划 12KB 给内核堆 */
#define configSUPPORT_STATIC_ALLOCATION 0
#define configSUPPORT_DYNAMIC_ALLOCATION 1
#define configTOTAL_HEAP_SIZE           ( (size_t) (12 * 1024) )
#define configHEAP_CLEAR_MEMORY_ON_FREE 0

/* 任务间通信所需功能 */
#define configUSE_MUTEXES               1
#define configUSE_RECURSIVE_MUTEXES     1
#define configUSE_COUNTING_SEMAPHORES   1
#define configUSE_QUEUE_SETS            0
#define configUSE_TASK_NOTIFICATIONS    1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES 1
#define configQUEUE_REGISTRY_SIZE       0
#define configUSE_APPLICATION_TASK_TAG  0

/* 软件定时器：本作业不用，关闭以省 RAM */
#define configUSE_TIMERS                0

/* 跟踪/统计：开启 TRACE_FACILITY 以支持 uxTaskGetSystemState() 任务自检
 * （不开启 STATS_FORMATTING_FUNCTIONS，避免 vTaskListTasks 依赖 snprintf） */
#define configUSE_TRACE_FACILITY        1
#define configUSE_STATS_FORMATTING_FUNCTIONS 0
#define configGENERATE_RUN_TIME_STATS   0

/* V11 中下列 API 由 INCLUDE_* 宏控制是否编译进内核，用到的必须置 1 */
#define INCLUDE_vTaskDelay              1
#define INCLUDE_xTaskDelayUntil         1
#define INCLUDE_vTaskSuspend            1
#define INCLUDE_vTaskDelete             1
#define INCLUDE_xTaskGetTickCount       1

/* ---- Cortex-M3 中断优先级（4 位抢占优先级）----
 * 规则：可调用 FreeRTOS API 的 ISR，其抢占优先级数值必须 >= 5。
 * 按键 EXTI / 串口 ISR 里若要用 xxxFromISR，优先级须设成 5~15。
 */
#define configPRIO_BITS                 4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY       15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  5
#define configKERNEL_INTERRUPT_PRIORITY \
        ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
        ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/* ---- 把内核中断服务程序映射到启动文件的向量名 ----
 * port.c 中定义的是 vPortSVCHandler / xPortPendSVHandler / xPortSysTickHandler，
 * 而 startup_stm32f10x_hd.s 期望的是 SVC_Handler / PendSV_Handler / SysTick_Handler。
 * 用宏映射后，port.c 的实现直接顶替这三个向量，无需改 port.c。
 * 因此必须删掉 stm32f10x_it.c 与 systick.c 里对应的空/旧实现。
 */
#define vPortSVCHandler                 SVC_Handler
#define xPortPendSVHandler              PendSV_Handler
#define xPortSysTickHandler             SysTick_Handler

/* 断言：出错时停在这里，方便调试 */
#define configASSERT( x )  if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

/* 允许在 ISR 之后强制上下文切换（port.c 需要） */
#define configUSE_DAEMON_TASK_STARTUP_HOOK 0

#endif /* FREERTOS_CONFIG_H */
