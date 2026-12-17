#include "dht11.h"
#include "delay.h"

/* ============================================================
 * dht11.c —— DHT11 单总线驱动（按野火指南者原理图 + 奥松说明书重写）
 *
 * 【原理图依据】野火_指南者原理图 第3页「DHT11/DS18B20接口」：
 *   U16 (DHT11/DS18B20)  1=VDD(3V3)  2=DATA  3=NC/GND  4=GND
 *   DATA 网络标号 PE6  ->  MCU U2-A: PE6 (第5脚)
 *   PE5 是红外接收(HS0038B)，PA8 是 BEEP，不要混用。
 *   板上该接口「默认没有」焊接外部上拉电阻，故总线上拉由
 *   MCU 内部上拉提供；MCU 侧必须用开漏/三态 IO。
 *
 * 【说明书依据】奥松 DHT11 说明书 V2022.12：
 *   5.1 单总线上必须有一个上拉电阻 Rp(典型4.7k)，且 MCU 与 DHT11
 *       必须通过「开漏或三态」的 IO 连到单总线 -> 不能用推挽输出。
 *   5.1 通信最小间隔 2s；上电后需等待 2s 才完成初始化。
 *   表7 Tbe 主机起始拉低 18~30ms(典型20ms)
 *       Tgo 主机释放总线 10~35µs
 *       Trel 响应低 78~88µs(83)  Treh 响应高 80~92µs(87)
 *       TLOW 位低电平 50~58µs(54)
 *       TH0  "0"高电平 23~27µs(24)   TH1 "1"高电平 68~74µs(71)
 *   5.2 一次 40bit，高位先传；校验字节 = 前4字节之和。
 *
 * 【本次修复 DHT11 error:1】
 *   1) 原来 DHT11_OUT() 配成推挽输出(0x3)，违反说明书「开漏/三态」
 *      要求；改为开漏输出 50MHz(0x7)，主机释放总线靠上拉，避免与
 *      DHT11 的开漏下拉发生总线冲突。
 *   2) 原来释放总线后固定 Delay_us(30) 才开始等应答，容易把 Tgo
 *      (10~35µs) 和 83µs 应答低电平的开头吃掉；改为释放后直接
 *      轮询等待电平翻转，按表7 逐段同步。
 *   3) 原来读位用「低电平结束后延时 40µs 采样」，对 bit0(高24µs)
 *      已经跨到下一位的低电平、余量极小；改为测量高电平宽度，
 *      阈值 ~40µs 区分 0/1，两侧余量都 >13µs。
 *   4) 去掉驱动内 0 间隔连续重试(违反 2s 最小通信间隔)，改为单次
 *      读取，由 dht11_task 的 2s 周期保证间隔。
 *
 * 数据脚：PE6 -> CRL bit[27:24]（引脚 0~7 用 CRL，6*4=24）
 *   开漏输出 50MHz：CNF=01 MODE=11 -> 0x7
 *   上拉/下拉输入 ：CNF=10 MODE=00 -> 0x8，且 ODR bit6=1 选上拉
 * ============================================================ */

#define DHT11_OUT()   do { GPIOE->CRL &= ~(0xFU << 24); GPIOE->CRL |= (0x7U << 24); } while (0)
#define DHT11_IN()    do { GPIOE->CRL &= ~(0xFU << 24); GPIOE->CRL |= (0x8U << 24); GPIOE->ODR |= (1U << 6); } while (0)
#define DHT11_LOW()   (GPIOE->BSRR = (1U << (6 + 16)))   /* 开漏拉低总线 */
#define DHT11_HIGH()  (GPIOE->BSRR = (1U << 6))          /* 开漏输出1=高阻，上拉为高 */
#define DHT11_READ()  ((GPIOE->IDR & (1U << 6)) ? 1U : 0U)

/* 超时计数：以 Delay_us(1) 循环为单位(实测约 1.3µs/次)，
 * 1000 次 ≈ 1.3ms，远大于表7 最长 92µs 的电平段。 */
#define DHT11_TIMEOUT  1000U

/* 高电平宽度阈值：TH0=24µs / TH1=71µs，取中间 ~40µs。
 * 计数单位为 Delay_us(1) 循环(含开销约 1.3µs)，故取 30。 */
#define DHT11_BIT_TH   30U

static uint8_t DHT11_ReadByte(uint8_t *ok);

void DHT11_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPEEN;  /* 使能 GPIOE 时钟(PE6) */
    Delay_Init();                        /* DWT 微秒延时，不占 SysTick */

    /* 说明书 5.4：初始化期间 MCU IO 应配置为开漏模式并输出高电平，
     * 保证单总线空闲为高。上电后 2s 内不要发起通信(任务里已等待)。 */
    DHT11_OUT();
    DHT11_HIGH();
}

/* 读 1 字节：等每位 50~58µs 低电平结束，再测高电平宽度判 0/1。
 * *ok=0 表示成功，=1 表示该位等低电平超时。 */
static uint8_t DHT11_ReadByte(uint8_t *ok)
{
    uint8_t byte = 0;
    uint8_t i;
    uint32_t t;

    *ok = 0U;
    for (i = 0U; i < 8U; i++)
    {
        /* 等 50~58µs 低电平结束(TLOW) */
        t = 0U;
        while (DHT11_READ() == 0U && t < DHT11_TIMEOUT) { Delay_us(1); t++; }
        if (t >= DHT11_TIMEOUT) { *ok = 1U; return byte; }

        /* 测高电平宽度：24µs->0，71µs->1 */
        t = 0U;
        while (DHT11_READ() == 1U && t < DHT11_TIMEOUT) { Delay_us(1); t++; }
        byte <<= 1;
        if (t > DHT11_BIT_TH) { byte |= 1U; }
    }
    return byte;
}

uint8_t DHT11_Read(DHT11_Data *data)
{
    uint8_t buf[5] = {0U, 0U, 0U, 0U, 0U};
    uint8_t i, ok;
    uint32_t t;
    uint8_t err;

    /* 关键：整个单总线事务关中断。FreeRTOS 下若被 SysTick/任务抢占，
     * 20ms 起始信号与 µs 级位时序会被打断 -> 传感器不应答(error:1)。
     * Delay_us 用 DWT 硬件计数器，关中断期间依然准确。 */
    __disable_irq();

    /* ---- 主机起始信号：Tbe 18~30ms，取 20ms ---- */
    DHT11_OUT();
    DHT11_LOW();
    Delay_us(20000);
    DHT11_HIGH();     /* 开漏输出1：释放总线，由上拉拉高 */
    DHT11_IN();       /* 切三态输入(上拉)，彻底释放，Tgo=10~35µs */

    err = 0U;
    do
    {
        /* ---- 等应答低电平 Trel(83µs) 出现 ---- */
        t = 0U;
        while (DHT11_READ() == 1U && t < DHT11_TIMEOUT) { Delay_us(1); t++; }
        if (t >= DHT11_TIMEOUT) { err = 1U; break; }   /* 未应答：error:1 */

        /* ---- 等应答低电平结束 ---- */
        t = 0U;
        while (DHT11_READ() == 0U && t < DHT11_TIMEOUT) { Delay_us(1); t++; }
        if (t >= DHT11_TIMEOUT) { err = 2U; break; }

        /* ---- 等应答高电平 Treh(87µs) 结束，之后开始 40bit 数据 ---- */
        t = 0U;
        while (DHT11_READ() == 1U && t < DHT11_TIMEOUT) { Delay_us(1); t++; }
        if (t >= DHT11_TIMEOUT) { err = 3U; break; }

        /* ---- 连续读 5 字节(40bit，高位先传) ---- */
        for (i = 0U; i < 5U; i++)
        {
            buf[i] = DHT11_ReadByte(&ok);
            if (ok != 0U) { err = 5U; break; }
        }
    } while (0);

    /* 通信结束，DHT11 释放总线；恢复主机侧空闲态 */
    DHT11_OUT();
    DHT11_HIGH();
    __enable_irq();

    if (err != 0U) return err;

    /* 校验字节 = 湿度高 + 湿度低 + 温度高 + 温度低 */
    if (buf[4] != (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]))
    {
        return 4U;
    }

    data->humi_int = buf[0];
    data->humi_dec = buf[1];
    data->temp_int = buf[2];
    data->temp_dec = buf[3];
    return 0U;
}
