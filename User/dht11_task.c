#include "app_config.h"
#include "dht11.h"
#include "usart.h"

/* ============================================================
 * dht11_task.c —— 任务⑤：DHT11 温湿度串口显示
 *   和昨天能跑的裸机版本完全一样的输出格式：
 *     Temp:26.0C  Humi:58.0%RH
 *     DHT11 error:N   (N=1~3 应答超时, 4=校验和错误, 5=数据位超时)
 *   每 2 秒上报一次；周期用 vTaskDelay（SysTick 滴答），
 *   DHT11 单总线微秒时序仍用昨天那份 delay.c(DWT)，
 *   不占 SysTick、不影响 RTOS 节拍。
 * ============================================================ */

void vTaskDht11(void *arg)
{
    DHT11_Data dht;
    uint8_t ret;
    (void)arg;

    /* 奥松说明书 5.1/5.4：DHT11 上电后需等待至少 2s 完成初始化，
     * 期间不要发起通信，否则传感器不应答（error:1）。 */
    vTaskDelay(pdMS_TO_TICKS(2000U));

    for (;;)
    {
        ret = DHT11_Read(&dht);

        xSemaphoreTake(g_uartMutex, portMAX_DELAY);
        if (ret == 0U)
        {
            USART_SendString("Temp:");
            Send2Digit(dht.temp_int);
            USART_SendChar('.');
            Send2Digit(dht.temp_dec);
            USART_SendString("C  Humi:");
            Send2Digit(dht.humi_int);
            USART_SendChar('.');
            Send2Digit(dht.humi_dec);
            USART_SendString("%RH\r\n");
        }
        else
        {
            USART_SendString("DHT11 error:");
            PrintU32((uint32_t)ret);
            USART_SendString("\r\n");
        }
        xSemaphoreGive(g_uartMutex);

        vTaskDelay(pdMS_TO_TICKS(2000U));
    }
}
