#include "psdk_hal_uart_port.h"

#include <string.h>

#include "main.h"
#include "dji_error.h"

/*
 * 真机版 UART HAL 适配 —— 直接对接 USART3 (PSDK E-Port 460800)。
 *
 * 收口策略：
 * - ReadData：直接从 HAL_UART_Receive 阻塞读取（短超时），PSDK 内部会循环调用
 * - WriteData：直接调用 HAL_UART_Transmit 阻塞发送
 * - 不需要 DMA，因为 PSDK SDK 内部已经有自己的缓冲和重试机制
 *
 * 已完成收口：YT_CLOSURE_POINT[PSDK_UART_HAL_REAL_IO] ✅
 */

typedef struct {
    bool isInited;
    uint32_t baudRate;
    UART_HandleTypeDef *huart;
} PsdkHalUartContext;

static PsdkHalUartContext s_ytPsdkUartContext[2];
static T_DjiHalUartDeviceInfo s_ytPsdkUartDeviceInfo = { .pid = 0xEA60U, .vid = 0x10C4U };

static PsdkHalUartContext *PsdkHalUart_GetContext(E_DjiHalUartNum uartNum)
{
    if ((int) uartNum < 0 || uartNum >= DJI_HAL_UART_NUM_1 + 1) {
        return NULL;
    }
    return &s_ytPsdkUartContext[uartNum];
}

T_DjiReturnCode PsdkHalUart_Init(E_DjiHalUartNum uartNum, uint32_t baudRate, T_DjiUartHandle *uartHandle)
{
    PsdkHalUartContext *context = PsdkHalUart_GetContext(uartNum);

    if (context == NULL || uartHandle == NULL) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    memset(context, 0, sizeof(*context));
    context->baudRate = baudRate;
    context->isInited = true;

    /*
     * E-Port Lite 主链路固定走 USART3（460800 bps），
     * 如果未来有第二条 UART 通道需求，可以在这里按 uartNum 分配。
     */
    context->huart = &huart3;

    /* 运行时动态更新波特率，确保和 PSDK SDK 协商的速率一致 */
    if (context->huart->Init.BaudRate != baudRate) {
        context->huart->Init.BaudRate = baudRate;
        HAL_UART_Init(context->huart);
    }

    *uartHandle = context;
    return DJI_RETURN_CODE_OK;
}

T_DjiReturnCode PsdkHalUart_DeInit(T_DjiUartHandle uartHandle)
{
    PsdkHalUartContext *context = (PsdkHalUartContext *) uartHandle;

    if (context == NULL) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    context->isInited = false;
    return DJI_RETURN_CODE_OK;
}

T_DjiReturnCode PsdkHalUart_ReadData(T_DjiUartHandle uartHandle, uint8_t *buf, uint32_t len, uint32_t *realLen)
{
    PsdkHalUartContext *context = (PsdkHalUartContext *) uartHandle;
    HAL_StatusTypeDef halStatus;

    if (context == NULL || buf == NULL || realLen == NULL || !context->isInited) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    /*
     * 使用短超时阻塞接收。PSDK SDK 会在自己的线程/任务里反复调用此函数，
     * 短超时既不会饿死调度器，又能及时拿到飞控下发的数据。
     * 超时 10ms 对于 460800 bps 足够收到数十字节。
     */
    halStatus = HAL_UART_Receive(context->huart, buf, (uint16_t) len, 10U);
    if (halStatus == HAL_OK) {
        *realLen = len;
    } else if (halStatus == HAL_TIMEOUT) {
        /* 超时时返回实际已收到的字节数 */
        *realLen = len - context->huart->RxXferCount;
    } else {
        *realLen = 0U;
        return DJI_RETURN_CODE_ERR_SYSTEM;
    }

    return DJI_RETURN_CODE_OK;
}

T_DjiReturnCode PsdkHalUart_WriteData(T_DjiUartHandle uartHandle, const uint8_t *buf, uint32_t len, uint32_t *realLen)
{
    PsdkHalUartContext *context = (PsdkHalUartContext *) uartHandle;
    HAL_StatusTypeDef halStatus;

    if (context == NULL || buf == NULL || realLen == NULL || !context->isInited) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    /* 阻塞发送，50ms 超时对 460800 bps 足以发送上千字节 */
    halStatus = HAL_UART_Transmit(context->huart, (uint8_t *) buf, (uint16_t) len, 50U);
    if (halStatus == HAL_OK) {
        *realLen = len;
    } else {
        *realLen = 0U;
        return DJI_RETURN_CODE_ERR_SYSTEM;
    }

    return DJI_RETURN_CODE_OK;
}

T_DjiReturnCode PsdkHalUart_GetStatus(E_DjiHalUartNum uartNum, T_DjiUartStatus *status)
{
    PsdkHalUartContext *context = PsdkHalUart_GetContext(uartNum);

    if (context == NULL || status == NULL) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    status->isConnect = context->isInited;
    return DJI_RETURN_CODE_OK;
}

T_DjiReturnCode PsdkHalUart_GetDeviceInfo(T_DjiHalUartDeviceInfo *deviceInfo)
{
    if (deviceInfo == NULL) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    *deviceInfo = s_ytPsdkUartDeviceInfo;
    return DJI_RETURN_CODE_OK;
}

void PsdkHalUart_PushRxData(E_DjiHalUartNum uartNum, const uint8_t *buf, uint32_t len)
{
    /*
     * 真机版不需要外部灌入数据，所有数据来自 USART3 硬件。
     * 保留此接口纯粹是为了不破坏头文件中已声明的 API 签名，
     * 便于未来做集成测试时仍然可以软件注入数据。
     */
    (void) uartNum;
    (void) buf;
    (void) len;
}
