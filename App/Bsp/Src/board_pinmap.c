#include "board_pinmap.h"

const char *YtBoardPinmap_GetUartName(YtBspUartInstance instance)
{
    switch (instance) {
        case YT_BSP_UART_USART1:
            return "USART1";
        case YT_BSP_UART_USART2:
            return "USART2";
        case YT_BSP_UART_USART3:
            return "USART3";
        case YT_BSP_UART_UART4:
            return "UART4";
        case YT_BSP_UART_UART5:
            return "UART5";
        default:
            return "UNKNOWN";
    }
}
