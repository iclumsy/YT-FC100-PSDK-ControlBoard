#include "main.h"

/**
 * @brief DMA 初始化
 *
 * DMA1 Stream5 → USART1_RX（灭火弹接收）
 * DMA1 Stream2 → UART4_RX （测距接收）
 */
void MX_DMA_Init(void)
{
    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();

    /* USART1_RX → DMA2 Stream2 Channel4 */
    HAL_NVIC_SetPriority(DMA2_Stream2_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream2_IRQn);

    /* UART4_RX → DMA1 Stream2 Channel4 */
    HAL_NVIC_SetPriority(DMA1_Stream2_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream2_IRQn);
}
