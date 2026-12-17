# FreeRTOS V11.3.3 —— 五个子任务（老师图示结构版）

## 一、工程结构（与老师投影一致）

```
Project/RVMDK（uv4）/iSO-STM32.uvprojx   ← Keil 工程
User/
  main.c              ← 主函数：BSP_Init + 建 AppTaskCreate + 启动调度器
  app_config.c/.h     ← BSP_Init、AppTaskCreate（临界区建5任务后自杀）、公共打印
  key_task.c          ← ①K1/K2 按键输入（EXTI中断→任务通知→消抖→分投队列）
  led_task.c          ← ②LED 灯控制 + 精准500ms轮播（vTaskDelayUntil）
  beep_task.c         ← ③蜂鸣器控制（K2/串口5 6）
  int_task.c          ← ④中断实验：USART1 RXNE 中断 -> 命令分发 + ?任务列表
  dht11_task.c        ← ⑤DHT11 温湿度串口显示（每2秒）
  rgb.c / beep.c / key.c / usart.c / dht11.c / systick.c / delay.c  ← 底层驱动
FreeRTOS/
  src/                ← 内核：tasks.c queue.c list.c timers.c ...（老师图 FreeRTOS/src）
  port/               ← port.c heap_4.c portmacro.h（老师图 FreeRTOS/port）
  include/            ← 内核头文件
  FreeRTOSConfig.h    ← 内核配置
```

左侧 Keil 工程树应看到：`USER` 组里有 main.c + 五个 `*_task.c` + app_config.c，最下面是 `FreeRTOS/src` 和 `FreeRTOS/port` 两个组——与老师图一致。

## 二、五项要求 → 五个任务

| 老师要求 | 任务文件 | 关键机制 |
|---|---|---|
| ① K1/K2 按键输入 | `key_task.c` | EXTI0/EXTI13 双边沿中断 → 任务通知 → 8ms 消抖 → 下降沿判断 |
| ② 中断控制 LED 灯 | `led_task.c` | 收 K1 命令队列；精准 500ms 换色 |
| ③ 中断控制蜂鸣器 | `beep_task.c` | 收 K2 命令队列，收到立即 GPIO 动作 |
| ④ 中断实验（串口接收） | `int_task.c` | RXNE 中断只写环形缓冲；任务取出做回显+命令分发 |
| ⑤ 温湿度显示 | `dht11_task.c` | DHT11 每 2 秒上报 |

> 滴答时钟替代 delay 是贯穿全部任务的统一要求：所有延时用 `vTaskDelay/pdMS_TO_TICKS`，全程无硬件定时器、无裸机空转。

> 老师的五项里"滴答时钟"是**贯穿所有任务的统一要求**，不是第六个任务，故按老师图的五个任务文件划分。

## 三、精准 500ms 的实现（老师重点）

`led_task.c` 里用 `vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(500))`：
- 基于 SysTick 绝对节拍，无累积误差，严格 500ms，不会出现 490/520 跳动
- **不用**任何 TIM 硬件定时器（全工程 TIM 调用数 = 0）
- **不用**裸机 `delay` 空转

## 四、按键与串口命令（功能严格互斥，互不串扰）

**按键（K1 / K2 / 板载 RESET 是三个独立的键）**

- **K1(PA0)** 只切灯：按一下灭灯，再按一下恢复 500ms 轮播；不碰蜂鸣器
- **K2(PC13)** 只切蜂鸣器：按一下响 SOS，再按一下停；不碰灯
- **RESET（NRST 硬件复位键）**：按下会让芯片重启（这是硬件行为，代码无法拦截）。本版通过 RCC 复位标志区分复位源：
  - 冷上电（POR）→ 灯正常 500ms 轮播
  - 按 RESET 键（NRST 复位）→ 开机后灯**保持灭**、蜂鸣器静音（不再自动亮起）。要恢复灯按 K1 或发串口 `7`
- 蜂鸣器默认静音（避免颜色命令时误响）

**串口命令表（2026-12-17 修复：各命令只作用于对应功能，绝不联动误响）**

| 输入 | 灯 | 蜂鸣器 |
|---|---|---|
| `1` | 只亮**红灯**（稳定保持） | 关 |
| `2` | 只亮**蓝灯**（稳定保持） | 关 |
| `3` | 只亮**绿灯**（稳定保持） | 关 |
| `4` | 只亮**黄灯**（稳定保持） | 关 |
| `5` | 灭 | 只响（SOS） |
| `6` | 保持原样不动 | 只关 |
| `7` | 恢复 500ms 自动轮播 | 响（SOS） |
| `0` | 全灭 | 全关 |
| `?` | 打印任务列表（自检） | — |

> 实现要点：新增 `CMD_LED_SILENT_OFF` / `CMD_BEEP_SILENT_OFF` 两条"静默命令"，让"亮灯命令"顺带静音蜂鸣器、"响铃命令"顺带灭灯都不打印多余提示；`int_task.c` 集中分发，各命令只投到该去的队列。旧版因上电默认蜂鸣器循环响 + 命令未互斥，导致"按颜色键伴随一声响"，已修复。

> **串口串合并（2026-12-17）**：`int_task.c` 用静默窗口把连续到达的字符合并成"一串"，只回显+执行最后一个字节（末位胜出）。窗口与字符个数无关——发 `1`、`123`、`1234`、`123456` 都只显示并执行末位，前面的字符不会逐字刷屏/乱切灯。窗口现取 **300ms**（原 30ms 太短，手动逐字符输入时字符间隔超过 30ms 会被拆成多串，表现为"只有一次发满 6 位才合并"），300ms 可覆盖手动敲键。注意：单字符命令也要等这个静默窗口结束才回显（约 0.3s 延迟，属正常）。

## 五、使用与验证

1. Keil 打开 `iSO-STM32.uvprojx`（或【点我打开】FreeRTOS五任务.uvprojx）
2. F7 Rebuild → 0 Error → Load 烧录 `Output/TTYY001.hex`
3. 串口助手 115200-8N1，上电看：
   - 每 2 秒一行 `Temp:..C  Humi:..%RH`（**串口平时只输出温湿度**，其余自动打印已按用户要求关闭）
   - 板子上七色灯每 500ms 换色（灯的状态请看板子，串口不再打印颜色）
   - 按 K1 灯灭/恢复，按 K2 蜂鸣器响/停
   - 按上表发 `1`~`7`、`0` 验证命令互斥（如发 `1` 只红灯不响、发 `5` 只响不亮）
4. 串口发 `?` 打印任务列表：`AppTaskCreate / KEY / LED / BEEP / INT / DHT11 / IDLE`（主任务+5 子任务+空闲），证明 FiveTasks 都在被调度。该列表只在主动发 `?` 时打印，平时不出现，不影响"串口只显示温湿度"。

## 六、版本说明

用 FreeRTOS Kernel V11.3.3（官方最新稳定内核）。核心 API 与群里 V9.0 完全一致，作业功能不受版本影响。V11 特有配置：`configTICK_TYPE_WIDTH_IN_BITS`、`INCLUDE_vTaskDelay=1`。

## 七、备份

修改 D 盘原工程前的备份在 `D:/ZZZ/YMY/Demo_Code/_bak_freertos_20261217/`，可随时还原。

## 八、最终验证记录（2026-12-17）

- Keil UV4 命令行 **全量 Rebuild**：`0 Error(s), 0 Warning(s)`
- 产物：`Output/TTYY001.hex`（43 KB）、`TTYY001.axf`（414 KB）
- 代码规模：Code=14808, RO=360, RW=152, ZI=13928（约 13.6 KB RAM，STM32F103ZE 64KB 足够）
- 中断向量映射核对通过：`vPortSVCHandler→SVC_Handler`、`xPortPendSVHandler→PendSV_Handler`、`xPortSysTickHandler→SysTick_Handler`；`stm32f10x_it.c` 与 `systick.c` 里的旧 SysTick 实现均已移除，无重复定义
- ISR 优先级核对通过：EXTI0 / EXTI15_10 / USART1 抢占优先级均为 6（≥ `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`=5），可安全用 `xTaskNotifyFromISR`
- 时序保护核对通过：DHT11 单总线读取用 `__disable_irq()` 保护，微秒延时应 DWT 计数器（不占 SysTick）
- 栈安全加固：`PrintTaskList()` 的 `TaskStatus_t[10]` 改为静态存储，UART 任务栈 128→160 word，避免按 `?` 打印任务表时栈溢出
- `【点我打开】FreeRTOS五任务.uvprojx` 与主工程文件清单一致，已单独编译验证通过

> 注：`User/freertos_tasks.c/.h` 是搭建过程中的早期草稿，**未加入工程**，可忽略；正式版是五个 `*_task.c` + `app_config.c`。
