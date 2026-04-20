#pragma once

#include <stdbool.h>
#include <stdint.h>

#define YT_PCA9685_CHANNEL_COUNT 16U

/* 初始化 PCA9685（50 Hz PWM 频率） */
void BspPca9685_Init(void);
/* 向指定 PCA9685 通道输出 PWM 值。 */
bool BspPca9685_WriteChannel(uint8_t channel, uint16_t pwmValue);
