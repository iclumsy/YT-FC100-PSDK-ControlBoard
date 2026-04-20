#include "bsp_at24c02.h"
#include "main.h"

#define AT24C02_ADDR   0xA0    /* 7-bit 0x50 左移 1 位 */
#define AT24C02_WRITE_DELAY_MS  5

/**
 * @brief 从 EEPROM 读取指定地址的数据
 */
bool BspAt24c02_Read(uint16_t address, uint8_t *buffer, size_t length)
{
    if (buffer == NULL || ((size_t)address + length) > YT_AT24C02_IMAGE_SIZE_BYTES) {
        return false;
    }

    return HAL_I2C_Mem_Read(&hi2c1, AT24C02_ADDR, address,
                            I2C_MEMADD_SIZE_8BIT, buffer,
                            (uint16_t)length, 200) == HAL_OK;
}

/**
 * @brief 写数据到 EEPROM（按 8 字节页写入，每页等待 5ms）
 */
bool BspAt24c02_Write(uint16_t address, const uint8_t *buffer, size_t length)
{
    size_t written = 0;

    if (buffer == NULL || ((size_t)address + length) > YT_AT24C02_IMAGE_SIZE_BYTES) {
        return false;
    }

    while (written < length) {
        /* AT24C02 页大小 8 字节，每次写入不能跨页边界 */
        uint16_t pageOffset = (uint16_t)((address + written) % 8);
        size_t   chunk      = 8 - pageOffset;
        if (chunk > (length - written)) {
            chunk = length - written;
        }

        if (HAL_I2C_Mem_Write(&hi2c1, AT24C02_ADDR,
                              (uint16_t)(address + written),
                              I2C_MEMADD_SIZE_8BIT,
                              (uint8_t *)&buffer[written],
                              (uint16_t)chunk, 200) != HAL_OK) {
            return false;
        }

        /* 等待页写入完成 */
        HAL_Delay(AT24C02_WRITE_DELAY_MS);
        written += chunk;
    }

    return true;
}
