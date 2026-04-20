#include "bsp_pca9685.h"
#include "main.h"

#define PCA9685_ADDR        0x80    /* 7-bit 0x40 左移 1 位 */
#define PCA9685_MODE1       0x00
#define PCA9685_PRESCALE    0xFE
#define PCA9685_LED0_ON_L   0x06

/**
 * @brief PCA9685 初始化：配置 50 Hz PWM（舵机标准频率）
 */
void BspPca9685_Init(void)
{
    uint8_t buf[2];

    /* 进入 SLEEP 模式以便设置预分频 */
    buf[0] = PCA9685_MODE1;
    buf[1] = 0x10;  /* SLEEP */
    HAL_I2C_Master_Transmit(&hi2c1, PCA9685_ADDR, buf, 2, 100);

    /* 预分频值 = round(25MHz / (4096 * 50Hz)) - 1 ≈ 121 */
    buf[0] = PCA9685_PRESCALE;
    buf[1] = 121;
    HAL_I2C_Master_Transmit(&hi2c1, PCA9685_ADDR, buf, 2, 100);

    /* 退出 SLEEP，启用自动递增 */
    buf[0] = PCA9685_MODE1;
    buf[1] = 0x20;  /* AI = 1, SLEEP = 0 */
    HAL_I2C_Master_Transmit(&hi2c1, PCA9685_ADDR, buf, 2, 100);

    HAL_Delay(5);

    /* 复位后追加 RESTART */
    buf[1] = 0xA0;  /* AI + RESTART */
    HAL_I2C_Master_Transmit(&hi2c1, PCA9685_ADDR, buf, 2, 100);
}

/**
 * @brief 写单通道 PWM 值
 * @param channel  0~15
 * @param pwmValue 0~4095
 */
bool BspPca9685_WriteChannel(uint8_t channel, uint16_t pwmValue)
{
    uint8_t buf[5];

    if (channel >= YT_PCA9685_CHANNEL_COUNT) {
        return false;
    }

    buf[0] = PCA9685_LED0_ON_L + (channel * 4);
    buf[1] = 0x00;                          /* ON_L  */
    buf[2] = 0x00;                          /* ON_H  */
    buf[3] = (uint8_t)(pwmValue & 0xFF);    /* OFF_L */
    buf[4] = (uint8_t)(pwmValue >> 8);      /* OFF_H */

    return HAL_I2C_Master_Transmit(&hi2c1, PCA9685_ADDR, buf, 5, 100) == HAL_OK;
}
