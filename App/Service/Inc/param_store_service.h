#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "yt_parameters.h"

/**
 * @brief 参数镜像存取服务。
 *
 * 这里的核心目标不是做复杂数据库，而是稳定保持老控制板的 64 字节 EEPROM 镜像兼容性。
 */
bool ParamStoreService_Load(YtParameters *params, const uint8_t *image64);
/* 只保存一个脏参数。 */
bool ParamStoreService_SaveDirtyItem(const YtParameters *params, YtParamId id);
/* 保存整块参数镜像。 */
bool ParamStoreService_SaveAll(const YtParameters *params);
