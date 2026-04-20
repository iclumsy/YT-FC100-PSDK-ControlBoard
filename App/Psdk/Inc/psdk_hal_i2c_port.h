#pragma once

#include "dji_platform.h"

T_DjiReturnCode PsdkHalI2c_Init(T_DjiHalI2cConfig i2cConfig, T_DjiI2cHandle *i2cHandle);
T_DjiReturnCode PsdkHalI2c_DeInit(T_DjiI2cHandle i2cHandle);
T_DjiReturnCode PsdkHalI2c_WriteData(T_DjiI2cHandle i2cHandle, uint16_t devAddress, const uint8_t *buf,
                                     uint32_t len, uint32_t *realLen);
T_DjiReturnCode PsdkHalI2c_ReadData(T_DjiI2cHandle i2cHandle, uint16_t devAddress, uint8_t *buf,
                                    uint32_t len, uint32_t *realLen);
