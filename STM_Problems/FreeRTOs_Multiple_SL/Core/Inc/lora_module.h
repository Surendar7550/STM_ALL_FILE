#ifndef LORA_MODULE_H
#define LORA_MODULE_H

extern char rxBuffer[256];

#include "main.h"
#include "lcd_module.h"

//extern char rxBuffer[256];
void TransmitCommand(uint8_t cmdIndex);
void ReceiveResponse(void);
void lora_config(void);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);

#endif // LORA_MODULE_H
