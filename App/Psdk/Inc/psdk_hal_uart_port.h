#pragma once

#include "dji_platform.h"

T_DjiReturnCode PsdkHalUart_Init(E_DjiHalUartNum uartNum, uint32_t baudRate, T_DjiUartHandle *uartHandle);
T_DjiReturnCode PsdkHalUart_DeInit(T_DjiUartHandle uartHandle);
T_DjiReturnCode PsdkHalUart_ReadData(T_DjiUartHandle uartHandle, uint8_t *buf, uint32_t len, uint32_t *realLen);
T_DjiReturnCode PsdkHalUart_WriteData(T_DjiUartHandle uartHandle, const uint8_t *buf, uint32_t len, uint32_t *realLen);
T_DjiReturnCode PsdkHalUart_GetStatus(E_DjiHalUartNum uartNum, T_DjiUartStatus *status);
T_DjiReturnCode PsdkHalUart_GetDeviceInfo(T_DjiHalUartDeviceInfo *deviceInfo);

void PsdkHalUart_PushRxData(E_DjiHalUartNum uartNum, const uint8_t *buf, uint32_t len);
