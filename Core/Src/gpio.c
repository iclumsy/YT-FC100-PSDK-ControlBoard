#include "main.h"
#include "board_pinmap.h"

/**
 * @brief GPIO 完整初始化
 *
 * 引脚分配：
 * - PA2  (USART2_TX)     调试串口
 * - PA3  (USART2_RX)     调试串口
 * - PA4  (INPUT_0)       急停/复位 上拉输入
 * - PA5  (INPUT_1)       预留输入
 * - PA6  (INPUT_2)       预留输入
 * - PA7  (INPUT_3)       预留输入
 * - PA9  (USART1_TX)     灭火弹
 * - PA10 (USART1_RX)     灭火弹
 * - PB0  (BUZZER)        蜂鸣器 推挽输出
 * - PB1  (STATUS_OUT)    状态输出 推挽
 * - PB2  (RS485_DIR)     RS485 方向控制
 * - PB6  (I2C1_SCL)      AT24C02 + PCA9685
 * - PB7  (I2C1_SDA)      AT24C02 + PCA9685
 * - PB8  (TM1637_CLK)    数码管时钟
 * - PB9  (TM1637_SDA)    数码管数据
 * - PB10 (USART3_TX)     PSDK
 * - PB11 (USART3_RX)     PSDK
 * - PC10 (UART4_TX)      测距
 * - PC11 (UART4_RX)      测距
 * - PC12 (UART5_TX)      RS485
 * - PD2  (UART5_RX)      RS485
 * - PD13 (STATUS_LED)    心跳 LED
 */
void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    /* 使能所有用到的 GPIO 时钟 */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    /* --- 输出：LED / 蜂鸣器 / RS485 方向 --- */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, GPIO_PIN_RESET);

    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;

    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2;  /* BUZZER, STATUS_OUT, RS485_DIR */
    HAL_GPIO_Init(GPIOB, &gpio);

    gpio.Pin = GPIO_PIN_13;  /* STATUS_LED */
    HAL_GPIO_Init(GPIOD, &gpio);

    /* --- 输入：PA4~PA7 面板/急停 上拉 --- */
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    gpio.Pin  = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* --- TM1637 CLK/SDA：PB8/PB9 开漏输出 --- */
    gpio.Mode  = GPIO_MODE_OUTPUT_OD;
    gpio.Pull  = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_MEDIUM;
    gpio.Pin   = GPIO_PIN_8 | GPIO_PIN_9;
    HAL_GPIO_Init(GPIOB, &gpio);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_SET);
}
