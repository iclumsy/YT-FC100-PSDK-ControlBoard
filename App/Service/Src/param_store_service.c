#include "param_store_service.h"

#include "bsp_at24c02.h"

bool ParamStoreService_Load(YtParameters *params, const uint8_t *image64)
{
    /* 仍按老控制板 64 字节参数镜像装载，保证 EEPROM 兼容边界不被改坏。 */
    return YtParameters_LoadImage(params, image64, YT_PARAMETER_IMAGE_SIZE_BYTES);
}

bool ParamStoreService_SaveDirtyItem(const YtParameters *params, YtParamId id)
{
    uint8_t encodedWord[2];
    uint16_t value;

    if (params == NULL || id < 0 || id >= YT_PARAM_COUNT) {
        return false;
    }

    /* 这里只写单个脏参数，配合存储任务的低频节奏，尽量减小 EEPROM 写阻塞。 */
    if (!YtParameters_IsItemDirty(params, id)) {
        return true;
    }

    /* 仍采用高字节在前的两字节存储格式，保持与历史参数镜像一致。 */
    value = params->raw[id];
    encodedWord[0] = (uint8_t) (value >> 8U);
    encodedWord[1] = (uint8_t) (value & 0xFFU);

    return BspAt24c02_Write((uint16_t) id * 2U, encodedWord, sizeof(encodedWord));
}

bool ParamStoreService_SaveAll(const YtParameters *params)
{
    uint8_t image[YT_PARAMETER_IMAGE_SIZE_BYTES];

    /* 整块保存主要用于初始化或特殊维护场景，日常运行优先走按项脏写。 */
    if (!YtParameters_Serialize(params, image, sizeof(image))) {
        return false;
    }

    return BspAt24c02_Write(0U, image, sizeof(image));
}
