#include "psdk_hal_i2c_port.h"

#include <string.h>

#include "main.h"
#include "dji_error.h"

/*
 * 真机版 I2C HAL 适配 —— 直接对接 I2C1 (PB6/PB7, 400KHz)。
 *
 * E-Port Lite 场景下 PSDK SDK 可能不会主动调用 I2C（取决于负载类型），
 * 但我们依然把真实的 HAL_I2C 调用落实到位，确保：
 * 1. 如果 PSDK 框架需要 I2C 协商也能无缝通过
 * 2. 未来挂载扩展传感器时直接可用
 *
 * 已完成收口：YT_CLOSURE_POINT[PSDK_I2C_HAL_REAL_IO] ✅
 */
typedef struct {
    bool isInited;
    T_DjiHalI2cConfig config;
    I2C_HandleTypeDef *hi2c;
} PsdkHalI2cContext;

static PsdkHalI2cContext s_ytPsdkI2cContext;

T_DjiReturnCode PsdkHalI2c_Init(T_DjiHalI2cConfig i2cConfig, T_DjiI2cHandle *i2cHandle)
{
    if (i2cHandle == NULL) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    memset(&s_ytPsdkI2cContext, 0, sizeof(s_ytPsdkI2cContext));
    s_ytPsdkI2cContext.isInited = true;
    s_ytPsdkI2cContext.config = i2cConfig;
    s_ytPsdkI2cContext.hi2c = &hi2c1;
    *i2cHandle = &s_ytPsdkI2cContext;
    return DJI_RETURN_CODE_OK;
}

T_DjiReturnCode PsdkHalI2c_DeInit(T_DjiI2cHandle i2cHandle)
{
    if (i2cHandle == NULL) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    s_ytPsdkI2cContext.isInited = false;
    return DJI_RETURN_CODE_OK;
}

T_DjiReturnCode PsdkHalI2c_WriteData(T_DjiI2cHandle i2cHandle, uint16_t devAddress, const uint8_t *buf,
                                     uint32_t len, uint32_t *realLen)
{
    PsdkHalI2cContext *context = (PsdkHalI2cContext *) i2cHandle;
    HAL_StatusTypeDef halStatus;

    if (context == NULL || buf == NULL || realLen == NULL || !context->isInited) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    /*
     * 使用 HAL_I2C_Master_Transmit 阻塞写入。
     * devAddress 已经是 7-bit 地址，HAL 库内部会左移并附加 R/W 位。
     * 100ms 超时对 400KHz I2C 足够传输上千字节。
     */
    halStatus = HAL_I2C_Master_Transmit(context->hi2c, devAddress << 1,
                                        (uint8_t *) buf, (uint16_t) len, 100U);
    if (halStatus == HAL_OK) {
        *realLen = len;
    } else {
        *realLen = 0U;
        return DJI_RETURN_CODE_ERR_SYSTEM;
    }

    return DJI_RETURN_CODE_OK;
}

T_DjiReturnCode PsdkHalI2c_ReadData(T_DjiI2cHandle i2cHandle, uint16_t devAddress, uint8_t *buf,
                                    uint32_t len, uint32_t *realLen)
{
    PsdkHalI2cContext *context = (PsdkHalI2cContext *) i2cHandle;
    HAL_StatusTypeDef halStatus;

    if (context == NULL || buf == NULL || realLen == NULL || !context->isInited) {
        return DJI_RETURN_CODE_ERR_PARAM;
    }

    halStatus = HAL_I2C_Master_Receive(context->hi2c, devAddress << 1,
                                       buf, (uint16_t) len, 100U);
    if (halStatus == HAL_OK) {
        *realLen = len;
    } else {
        *realLen = 0U;
        return DJI_RETURN_CODE_ERR_SYSTEM;
    }

    return DJI_RETURN_CODE_OK;
}
