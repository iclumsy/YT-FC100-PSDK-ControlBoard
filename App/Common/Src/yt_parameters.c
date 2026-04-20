#include "yt_parameters.h"

#include <string.h>

/**
 * 默认值直接沿用老工程 `init_temp[]` 的起始语义，
 * 这样新板第一次上电时，整体行为更接近原控制板。
 */
static const uint16_t kYtDefaultParameters[YT_PARAM_COUNT] = {
    999U, 100U, 5U, 10U, 2U, 0U, 10U, 0U,
    0U, 0U, 0U, 2U, 0U, 0U, 0U, 0U,
    30U, 30U, 120U, 6U, 0U, 0U, 0U, 0U,
    0U, 0U, 0U, 0U, 56U, 0U, 0U, 0U
};

static bool YtParameters_IsValidId(YtParamId id)
{
    return id >= 0 && id < YT_PARAM_COUNT;
}

YtParameters YtParameters_MakeDefaults(void)
{
    YtParameters params;

    /* 先整体清零，再覆盖默认参数，保证保留位也有确定初值。 */
    memset(&params, 0, sizeof(params));
    memcpy(params.raw, kYtDefaultParameters, sizeof(kYtDefaultParameters));
    return params;
}

size_t YtParameters_GetSerializedSize(void)
{
    return YT_PARAMETER_IMAGE_SIZE_BYTES;
}

bool YtParameters_SetRaw(YtParameters *params, YtParamId id, uint16_t value)
{
    uint32_t dirtyBit;

    if (params == NULL || !YtParameters_IsValidId(id)) {
        return false;
    }

    /* 值没变就不重复打脏标记，减少不必要的 EEPROM 写回。 */
    if (params->raw[id] == value) {
        return true;
    }

    params->raw[id] = value;
    dirtyBit = (uint32_t) 1UL << (uint32_t) id;
    params->dirtyMask |= dirtyBit;
    params->dirty = true;

    return true;
}

bool YtParameters_IsItemDirty(const YtParameters *params, YtParamId id)
{
    uint32_t dirtyBit;

    if (params == NULL || !YtParameters_IsValidId(id)) {
        return false;
    }

    dirtyBit = (uint32_t) 1UL << (uint32_t) id;
    return (params->dirtyMask & dirtyBit) != 0U;
}

void YtParameters_ClearDirty(YtParameters *params, YtParamId id)
{
    uint32_t dirtyBit;

    if (params == NULL || !YtParameters_IsValidId(id)) {
        return;
    }

    dirtyBit = (uint32_t) 1UL << (uint32_t) id;
    params->dirtyMask &= ~dirtyBit;
    params->dirty = params->dirtyMask != 0U;
}

bool YtParameters_LoadImage(YtParameters *params, const uint8_t *image, size_t imageLen)
{
    size_t index;

    if (params == NULL || image == NULL || imageLen < YT_PARAMETER_IMAGE_SIZE_BYTES) {
        return false;
    }

    /* EEPROM 镜像仍按每项 2 字节、高字节在前的格式恢复。 */
    for (index = 0; index < YT_PARAMETER_SLOT_COUNT; ++index) {
        size_t offset = index * 2U;
        params->raw[index] = (uint16_t) (((uint16_t) image[offset] << 8U) |
                                         ((uint16_t) image[offset + 1U]));
    }

    params->dirty = false;
    params->dirtyMask = 0U;
    return true;
}

bool YtParameters_Serialize(const YtParameters *params, uint8_t *image, size_t imageLen)
{
    size_t index;

    if (params == NULL || image == NULL || imageLen < YT_PARAMETER_IMAGE_SIZE_BYTES) {
        return false;
    }

    /* 序列化顺序必须和旧工程保持一致，否则历史参数镜像就无法直接复用。 */
    for (index = 0; index < YT_PARAMETER_SLOT_COUNT; ++index) {
        size_t offset = index * 2U;
        image[offset] = (uint8_t) (params->raw[index] >> 8U);
        image[offset + 1U] = (uint8_t) (params->raw[index] & 0xFFU);
    }

    return true;
}
