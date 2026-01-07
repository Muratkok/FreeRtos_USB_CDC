/*
 * threads.c
 *
 *  Created on: Dec 26, 2025
 *      Author: murad
 */
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
#include "usbd_def.h"
#include "usbd_cdc_if.h"
#include "stream_buffer.h"
#include "threads.h"

/* Stream tanımı */
StreamBufferHandle_t usbRxStream;
StreamBufferHandle_t usbTxStream;
extern uint8_t USBD_CDC_ReceivePacket(USBD_HandleTypeDef *pdev);
extern USBD_HandleTypeDef hUsbDeviceFS;
#ifdef IWDG_ENABLE
extern IWDG_HandleTypeDef hiwdg;
extern TaskHandle_t supervisorHandle;
#endif
/* PC’ye veri gönderen thread */

/* USB’den gelen veriyi alan thread */

void UsbRxThread(void *argument) {
	//uint8_t rxBuf[1024] = {0};
	const char *headerMsg = "Transmit data!\r\n";
	uint8_t rxBuf[512] = {0};
	uint8_t *transmitData = NULL;
	//size_t transmitSize = 0;
	for (;;) {
		size_t len = xStreamBufferReceive(
			usbRxStream,
		    rxBuf,
		    sizeof(rxBuf),
			pdMS_TO_TICKS(100)
		);
		if(len > 0)
		{
			size_t headerLen = strlen(headerMsg);
			size_t totalLen  = headerLen + len + 2; // \r\n

			transmitData = pvPortMalloc(totalLen + 1); // +1 for '\0'

			if (transmitData != NULL)
			{
				memset(transmitData, 0, totalLen + 1);

				memcpy(transmitData, headerMsg, headerLen);
				memcpy(transmitData + headerLen, rxBuf, len);

				transmitData[headerLen + len]     = '\r';
				transmitData[headerLen + len + 1] = '\n';
				xStreamBufferSend(
					usbTxStream,
					transmitData,
					totalLen,
					portMAX_DELAY
				);

				vPortFree(transmitData);
				transmitData = NULL;
			}
		}
#ifdef IWDG_ENABLE
			xTaskNotifyGive(supervisorHandle);   // Supervisor’a heartbeat
#endif

	}
}

/* PC’ye veri gönderen thread */
void UsbTxThread(void *argument) {
	//const char *headerMsg = "txthreadMsg data!\r\n";
	uint8_t txBuf[512] = {0};
	for (;;) {
			size_t len = xStreamBufferReceive(
				usbTxStream,
				txBuf,
				sizeof(txBuf),
				pdMS_TO_TICKS(100)
			);
			if(len > 0)
			{
				while (CDC_Transmit_FS(txBuf, len) == USBD_BUSY)
				{
					vTaskDelay(pdMS_TO_TICKS(2));
				}
			}
#ifdef IWDG_ENABLE
			xTaskNotifyGive(supervisorHandle);   // Supervisor’a heartbeat
#endif

	}
}
#ifdef IWDG_ENABLE
/* PC’ye veri gönderen thread */
void SupervisorThread(void *argument) {
	//const char *headerMsg = "txthreadMsg data!\r\n";
    const TickType_t period = pdMS_TO_TICKS(500); // 0.5 s kontrol
    uint32_t notifyCount;

    for (;;) {
        // Belirli süre içinde kaç notify geldiğini say
        notifyCount = ulTaskNotifyTake(pdTRUE, period);

        if (notifyCount >= EXPECTED_TASKS) {
            HAL_IWDG_Refresh(&hiwdg);   // Watchdog besle
        } else {
            // Eksik notify → besleme yok, reset’e izin ver
            // İstersen LED yak veya logla
        }
    }

}
#endif
