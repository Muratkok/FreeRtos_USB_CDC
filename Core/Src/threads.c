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
#include "queue.h"
#include "usbd_cdc_if.h"
#include "stream_buffer.h"

/* Stream tanımı */
osMessageQueueId_t usbQueue;
StreamBufferHandle_t usbStream;
extern uint8_t USBD_CDC_ReceivePacket(USBD_HandleTypeDef *pdev);
extern USBD_HandleTypeDef hUsbDeviceFS;
/* PC’ye veri gönderen thread */

/* USB’den gelen veriyi alan thread */

void UsbRxThread(void *argument) {
	//uint8_t rxBuf[1024] = {0};
	const char *headerMsg = "Transmit data!\r\n";
	uint8_t rxBuf[1024] = {0};
	uint8_t *transmitData = NULL;
	for (;;) {
		//if (xQueueReceive(usbQueue, &rxByte, portMAX_DELAY) == pdPASS) {
		//	// BURAYA GİRER ✔️
		//}
		size_t len = xStreamBufferReceive(
		    usbStream,
		    rxBuf,
		    sizeof(rxBuf),
		    portMAX_DELAY
		);
		size_t transmitSize = strlen(headerMsg)+len;
		transmitData = malloc(transmitSize+1);
		if(transmitData != NULL)
		{
			memset(transmitData,0,transmitSize+1);
			memcpy(transmitData,headerMsg,strlen(headerMsg));
			memcpy(&transmitData[strlen(headerMsg)],rxBuf,len);
			CDC_Transmit_FS((uint8_t*) transmitData, transmitSize);
			free(transmitData);
		}
	}
}

/* PC’ye veri gönderen thread */
void UsbTxThread(void *argument) {
	const char *headerMsg = "txthreadMsg data!\r\n";
//	uint8_t rxBuf[1024] = {0};
//	uint8_t *transmitData = NULL;
	for (;;) {
		CDC_Transmit_FS((uint8_t*) headerMsg, strlen(headerMsg));
		osDelay(1000); // 1 saniyede bir gönder
	}
}

/* USB CDC callback */
extern void HAL_GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
uint8_t CDC_Receive_FS(uint8_t *Buf, uint32_t *Len) {
	 BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	 for(uint32_t i = 0; i < *Len; i++)
	 {
	 xQueueSendFromISR(usbQueue, &Buf[i], &xHigherPriorityTaskWoken);
	 }

	 USBD_CDC_ReceivePacket(&hUsbDeviceFS);

	 portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

/*	 return USBD_OK;
	HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12); // 👈 ŞART

	USBD_CDC_ReceivePacket(&hUsbDeviceFS);
	return USBD_OK;
	*/
}

