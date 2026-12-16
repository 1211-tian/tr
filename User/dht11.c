#include "dht11.h"
#include "delay.h"

/* ---------- DHT11 数据脚：PE6（按实际接线）----------
 * CRL 中 PE6 对应 bit[27:24]（每脚 4 位，6*4=24）
 * 推挽输出 50MHz：CNF=00 MODE=11 -> 0x3
 * 上拉输入      ：CNF=10 MODE=00 -> 0x8，且 ODR bit6=1
 * 用内部上拉，未焊外部 4.7k 电阻时也能工作。
 */
#define DHT11_OUT()   do { GPIOE->CRL &= ~(0xFU << 24); GPIOE->CRL |= (0x3U << 24); } while (0)
#define DHT11_IN()    do { GPIOE->CRL &= ~(0xFU << 24); GPIOE->CRL |= (0x8U << 24); GPIOE->ODR |= (1U << 6); } while (0)
#define DHT11_LOW()   (GPIOE->BSRR = (1U << (6 + 16)))   /* PE6 = 0 */
#define DHT11_HIGH()  (GPIOE->BSRR = (1U << 6))          /* PE6 = 1 */
#define DHT11_READ()  ((GPIOE->IDR & (1U << 6)) ? 1U : 0U)

/* 超时计数：放大到 1000us，容忍接线/传感器响应偏慢 */
#define DHT11_TIMEOUT  1000U
/* 自动重试次数 */
#define DHT11_RETRY    3U

static uint8_t DHT11_ReadByte(void);

void DHT11_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPEEN;  /* 使能 GPIOE 时钟（PE6） */
    Delay_Init();                         /* 初始化 microsecond 延时 */
    DHT11_HIGH();                         /* 总线空闲为高 */
    DHT11_OUT();
}

/* 读 1 字节：经典采样法。
 * 每 bit 以 50us 低电平开始，低结束后延时 40us 采样：
 *   高电平(约70us) = 1，低电平(约26us) = 0 */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t byte = 0;
    uint8_t i;
    uint32_t t;

    for (i = 0; i < 8; i++)
    {
        t = 0;
        while (DHT11_READ() == 0 && t < DHT11_TIMEOUT) { Delay_us(1); t++; }  /* 等 50us 低结束 */
        Delay_us(40);                                                        /* 延时后采样 */
        byte <<= 1;
        if (DHT11_READ() != 0) { byte |= 1; }
    }
    return byte;
}

uint8_t DHT11_Read(DHT11_Data *data)
{
    uint8_t buf[5] = {0, 0, 0, 0, 0};
    uint8_t i, r;
    uint32_t t;
    uint8_t err = 0;

    for (r = 0; r < DHT11_RETRY; r++)
    {
        /* 主机起始信号：拉低 >=18ms，再释放 20~40us */
        DHT11_OUT();
        DHT11_LOW();
        Delay_us(20000);
        DHT11_HIGH();
        DHT11_IN();
        Delay_us(30);

        /* 关中断，保证读时序不被 SysTick 打断 */
        __disable_irq();

        /* 等 DHT11 应答：低 80us + 高 80us */
        t = 0;
        while (DHT11_READ() == 1 && t < DHT11_TIMEOUT) { Delay_us(1); t++; }
        if (t >= DHT11_TIMEOUT) { err = 1; __enable_irq(); continue; }

        t = 0;
        while (DHT11_READ() == 0 && t < DHT11_TIMEOUT) { Delay_us(1); t++; }
        if (t >= DHT11_TIMEOUT) { err = 2; __enable_irq(); continue; }

        t = 0;
        while (DHT11_READ() == 1 && t < DHT11_TIMEOUT) { Delay_us(1); t++; }
        if (t >= DHT11_TIMEOUT) { err = 3; __enable_irq(); continue; }

        /* 连续读 5 字节 */
        for (i = 0; i < 5; i++)
        {
            buf[i] = DHT11_ReadByte();
        }
        __enable_irq();

        /* 校验和：前 4 字节之和 = 第 5 字节 */
        if (buf[4] == (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]))
        {
            data->humi_int = buf[0];
            data->humi_dec = buf[1];
            data->temp_int = buf[2];
            data->temp_dec = buf[3];
            return 0;
        }
        err = 4;
    }

    return err;   /* 1~3=应答超时，4=校验和错误 */
}
