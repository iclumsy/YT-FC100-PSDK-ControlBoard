#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* --- 全局 HAL 外设句柄 --- */
extern I2C_HandleTypeDef  hi2c1;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart5;
extern DMA_HandleTypeDef  hdma_usart1_rx;
extern DMA_HandleTypeDef  hdma_uart4_rx;

/* --- 外设初始化 --- */
void SystemClock_Config(void);
void MX_GPIO_Init(void);
void MX_DMA_Init(void);
void MX_I2C1_Init(void);
void MX_USART1_UART_Init(void);
void MX_USART2_UART_Init(void);
void MX_USART3_UART_Init(void);
void MX_UART4_Init(void);
void MX_UART5_Init(void);
void MX_TIM1_Init(void);

/* --- 调度器 --- */
void MX_FREERTOS_Init(void);
void MX_FREERTOS_RunSchedulerStep(void);
void MX_TIM1_WaitSchedulerTick(void);

/* --- 系统 --- */
void SystemInit(void);
extern uint32_t SystemCoreClock;
void Error_Handler(void);
