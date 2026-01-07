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
#include "stdio.h"

/* Stream tanımı */
StreamBufferHandle_t usbRxStream;
StreamBufferHandle_t usbTxStream;
extern uint8_t USBD_CDC_ReceivePacket(USBD_HandleTypeDef *pdev);
extern USBD_HandleTypeDef hUsbDeviceFS;
/* PC’ye veri gönderen thread */

/* USB’den gelen veriyi alan thread */

void UsbRxThread(void *argument) {
	//uint8_t rxBuf[1024] = {0};
	const char *headerMsg = "Transmit data!\r\n";
	uint8_t rxBuf[1024] = {0};
	uint8_t *transmitData = NULL;
	//size_t transmitSize = 0;
	for (;;) {
		//if (xQueueReceive(usbQueue, &rxByte, portMAX_DELAY) == pdPASS) {
		//	// BURAYA GİRER ✔️
		//}
		size_t len = xStreamBufferReceive(
			usbRxStream,
		    rxBuf,
		    sizeof(rxBuf),
		    portMAX_DELAY
		);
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

		    CDC_Transmit_FS((uint8_t*)transmitData, totalLen);

		    vPortFree(transmitData);
		}
	}
}

/* PC’ye veri gönderen thread */
void UsbTxThread(void *argument) {
	//const char *headerMsg = "txthreadMsg data!\r\n";
	uint8_t txBuf[1024] = {0};
	for (;;) {
			size_t len = xStreamBufferReceive(
				usbTxStream,
				txBuf,
				sizeof(txBuf),
				portMAX_DELAY
			);

			while (CDC_Transmit_FS(txBuf, len) == USBD_BUSY)
			{
				vTaskDelay(pdMS_TO_TICKS(2));
			}
	}
}

