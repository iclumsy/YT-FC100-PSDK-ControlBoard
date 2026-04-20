#include "main.h"
#include "stm32f4xx_hal.h"

/* --- HAL 外设句柄（全局，供 BSP / 中断回调使用） --- */
I2C_HandleTypeDef  hi2c1;
UART_HandleTypeDef huart1;   /* 灭火弹 9600 半双工 */
UART_HandleTypeDef huart2;   /* 调试 921600         */
UART_HandleTypeDef huart3;   /* PSDK E-Port 460800  */
UART_HandleTypeDef huart4;   /* 测距/高度 115200    */
UART_HandleTypeDef huart5;   /* RS485 预留 9600     */
DMA_HandleTypeDef  hdma_usart1_rx;
DMA_HandleTypeDef  hdma_uart4_rx;

int main(void)
{
    HAL_Init();
    SystemClock_Config();   /* 168 MHz */
    MX_GPIO_Init();
    MX_DMA_Init();
    MX_I2C1_Init();
    MX_USART1_UART_Init();
    MX_USART2_UART_Init();
    MX_USART3_UART_Init();
    MX_UART4_Init();
    MX_UART5_Init();
    MX_TIM1_Init();
    MX_FREERTOS_Init();

    while (1) {
        MX_TIM1_WaitSchedulerTick();
        MX_FREERTOS_RunSchedulerStep();
    }
}

/**
 * @brief 168 MHz 系统时钟配置
 *        HSE 8 MHz → PLL → SYSCLK 168 MHz
 *        APB1 42 MHz / APB2 84 MHz
 */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState       = RCC_HSE_ON;
    osc.PLL.PLLState   = RCC_PLL_ON;
    osc.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM       = 8;
    osc.PLL.PLLN       = 336;
    osc.PLL.PLLP       = RCC_PLLP_DIV2;   /* 168 MHz */
    osc.PLL.PLLQ       = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        Error_Handler();
    }

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                       | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;    /* 42 MHz  */
    clk.APB2CLKDivider = RCC_HCLK_DIV2;    /* 84 MHz  */
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) {
        Error_Handler();
    }

    SystemCoreClock = 168000000U;
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}
