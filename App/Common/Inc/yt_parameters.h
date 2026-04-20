#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "yt_param_ids.h"

#define YT_PARAMETER_SLOT_COUNT          ((size_t) YT_PARAM_COUNT)
#define YT_PARAMETER_IMAGE_SIZE_BYTES    (YT_PARAMETER_SLOT_COUNT * sizeof(uint16_t))

/**
 * @brief 新控制板在内存中的标准参数镜像。
 *
 * `raw[]` 继续保持老参数顺序；
 * `dirtyMask` 用来标记哪些参数被改过，便于后续按项延迟写回 EEPROM。
 */
typedef struct {
    uint16_t raw[YT_PARAM_COUNT];
    bool dirty;
    uint32_t dirtyMask;
} YtParameters;

/* 生成默认参数镜像。 */
YtParameters YtParameters_MakeDefaults(void);
/* 返回参数镜像序列化后的总字节数。 */
size_t YtParameters_GetSerializedSize(void);
/* 修改一个参数槽位，并打上脏标记。 */
bool YtParameters_SetRaw(YtParameters *params, YtParamId id, uint16_t value);
/* 查询某个参数是否处于脏状态。 */
bool YtParameters_IsItemDirty(const YtParameters *params, YtParamId id);
/* 清除某个参数的脏标记。 */
void YtParameters_ClearDirty(YtParameters *params, YtParamId id);
/* 从 EEPROM 镜像加载参数。 */
bool YtParameters_LoadImage(YtParameters *params, const uint8_t *image, size_t imageLen);
/* 把内存参数镜像序列化成 EEPROM 字节流。 */
bool YtParameters_Serialize(const YtParameters *params, uint8_t *image, size_t imageLen);
