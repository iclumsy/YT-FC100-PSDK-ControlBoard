#pragma once

#include <stdint.h>

#define YT_TM1637_DIGIT_COUNT 6U

/* 写入一帧待显示的 TM1637 段码数据。 */
void BspTm1637_WriteDigits(const uint8_t digits[YT_TM1637_DIGIT_COUNT]);
/* 读取当前按键掩码。 */
uint8_t BspTm1637_ReadKeys(void);

/* 下面两项主要用于宿主测试模拟面板输入输出。 */
void BspTm1637_SetMockKeys(uint8_t keyMask);
void BspTm1637_GetLastDigits(uint8_t digits[YT_TM1637_DIGIT_COUNT]);
