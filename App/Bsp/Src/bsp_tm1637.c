#include "bsp_tm1637.h"
#include "main.h"
#include "board_pinmap.h"

/* TM1637 GPIO 位操作宏 */
#define TM_CLK_PORT  GPIOB
#define TM_CLK_PIN   GPIO_PIN_8
#define TM_SDA_PORT  GPIOB
#define TM_SDA_PIN   GPIO_PIN_9

#define TM_CLK_H()   HAL_GPIO_WritePin(TM_CLK_PORT, TM_CLK_PIN, GPIO_PIN_SET)
#define TM_CLK_L()   HAL_GPIO_WritePin(TM_CLK_PORT, TM_CLK_PIN, GPIO_PIN_RESET)
#define TM_SDA_H()   HAL_GPIO_WritePin(TM_SDA_PORT, TM_SDA_PIN, GPIO_PIN_SET)
#define TM_SDA_L()   HAL_GPIO_WritePin(TM_SDA_PORT, TM_SDA_PIN, GPIO_PIN_RESET)
#define TM_SDA_R()   HAL_GPIO_ReadPin(TM_SDA_PORT, TM_SDA_PIN)

static void TM_DelayUs(uint32_t us)
{
    /* 168MHz 下粗略延时，TM1637 时序很宽松 */
    volatile uint32_t n = us * 42;
    while (n--);
}

/* 七段码表 0-F 及附加字符 */
static const uint8_t kSegTable[16] = {
    0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,
    0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71
};

static void TM_Start(void)
{
    TM_CLK_H(); TM_SDA_H(); TM_DelayUs(2);
    TM_SDA_L(); TM_DelayUs(2);
    TM_CLK_L(); TM_DelayUs(2);
}

static void TM_Stop(void)
{
    TM_CLK_L(); TM_SDA_L(); TM_DelayUs(2);
    TM_CLK_H(); TM_DelayUs(2);
    TM_SDA_H(); TM_DelayUs(2);
}

static void TM_WriteByte(uint8_t byte)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        TM_CLK_L(); TM_DelayUs(2);
        if (byte & 0x01) TM_SDA_H(); else TM_SDA_L();
        byte >>= 1;
        TM_CLK_H(); TM_DelayUs(2);
    }
    /* ACK */
    TM_CLK_L(); TM_SDA_H(); TM_DelayUs(2);
    TM_CLK_H(); TM_DelayUs(2);
    TM_CLK_L(); TM_DelayUs(2);
}

static uint8_t TM_ReadByte(void)
{
    uint8_t byte = 0, i;
    TM_SDA_H(); /* 释放 SDA 让 TM1637 驱动 */
    for (i = 0; i < 8; i++) {
        TM_CLK_L(); TM_DelayUs(2);
        TM_CLK_H(); TM_DelayUs(2);
        byte >>= 1;
        if (TM_SDA_R()) byte |= 0x80;
    }
    return byte;
}

/**
 * @brief 显示 digits[0..5] 到 TM1637
 *        digits 值 0~15 自动查段码表
 */
void BspTm1637_WriteDigits(const uint8_t digits[YT_TM1637_DIGIT_COUNT])
{
    uint8_t i;
    if (digits == NULL) return;

    /* 设置自动递增地址 */
    TM_Start();
    TM_WriteByte(0x40);
    TM_Stop();

    /* 从地址 0 开始写 */
    TM_Start();
    TM_WriteByte(0xC0);
    for (i = 0; i < YT_TM1637_DIGIT_COUNT; i++) {
        uint8_t seg = (digits[i] < 16) ? kSegTable[digits[i]] : 0x00;
        TM_WriteByte(seg);
    }
    TM_Stop();

    /* 亮度 = 最高 */
    TM_Start();
    TM_WriteByte(0x8F);
    TM_Stop();
}

/**
 * @brief 读取 TM1637 按键扫描值
 * @return 按键掩码 bit0=K1 bit1=K2 ...
 */
uint8_t BspTm1637_ReadKeys(void)
{
    uint8_t raw;

    TM_Start();
    TM_WriteByte(0x42);  /* 读键命令 */
    raw = TM_ReadByte();
    TM_Stop();

    /* 将 TM1637 原始扫描码转为简单掩码 */
    uint8_t keys = 0;
    if (raw & 0x01) keys |= 0x01; /* OK   */
    if (raw & 0x02) keys |= 0x02; /* UP   */
    if (raw & 0x04) keys |= 0x04; /* DOWN */
    if (raw & 0x08) keys |= 0x08; /* BACK */
    return keys;
}
