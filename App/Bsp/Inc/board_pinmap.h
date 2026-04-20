#pragma once

#include <stdint.h>

/**
 * @brief 新控制板预留 UART 实例枚举。
 *
 * 这里故意用稳定的数字值，而不是直接依赖 STM32 寄存器定义，
 * 方便宿主测试、日志和文档说明统一使用。
 */
typedef enum {
    YT_BSP_UART_USART1 = 1,
    YT_BSP_UART_USART2 = 2,
    YT_BSP_UART_USART3 = 3,
    YT_BSP_UART_UART4 = 4,
    YT_BSP_UART_UART5 = 5
} YtBspUartInstance;

/* 各功能口固定路由。 */
#define YT_PSDK_UART_INSTANCE            YT_BSP_UART_USART3
#define YT_BOMB_UART_INSTANCE            YT_BSP_UART_USART1
#define YT_DEBUG_UART_INSTANCE           YT_BSP_UART_USART2
#define YT_RANGE_UART_INSTANCE           YT_BSP_UART_UART4
#define YT_RS485_UART_INSTANCE           YT_BSP_UART_UART5

/* TM1637 显示与按键扫描引脚。 */
#define YT_TM1637_CLK_PIN                8U
#define YT_TM1637_SDA_PIN                9U

/* 板级辅助信号。 */
#define YT_RS485_DIR_PIN                 2U
#define YT_STATUS_LED_PIN                13U
#define YT_BUZZER_PIN                    0U
#define YT_STATUS_OUT_PIN                1U

/* 本地离散输入口，预留给面板和硬线控制。 */
#define YT_LOCAL_INPUT_0_PIN             4U
#define YT_LOCAL_INPUT_1_PIN             5U
#define YT_LOCAL_INPUT_2_PIN             6U
#define YT_LOCAL_INPUT_3_PIN             7U

/**
 * @brief 返回便于日志和诊断显示的 UART 名称。
 */
const char *YtBoardPinmap_GetUartName(YtBspUartInstance instance);
