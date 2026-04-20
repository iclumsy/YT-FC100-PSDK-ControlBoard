#include "height_source_service.h"

#include <stddef.h>

void HeightSourceService_Init(HeightSourceService *service)
{
    if (service == NULL) {
        return;
    }

    /* 默认先保留外部测距优先的习惯，和老控制板现场接线方式更接近。 */
    service->selectedSource = YT_HEIGHT_SOURCE_EXTERNAL_RANGE;
    service->externalRangeDm = 0U;
    service->psdkHeightDm = 0U;
    service->hasExternalRange = false;
    service->hasPsdkHeight = false;
}

void HeightSourceService_SetSource(HeightSourceService *service, YtHeightSourceKind source)
{
    if (service == NULL) {
        return;
    }

    /* 这里只记录“当前选谁”，不主动清除其他来源缓存，便于随时切回。 */
    service->selectedSource = source;
}

void HeightSourceService_UpdateFromExternalRange(HeightSourceService *service, uint16_t heightDm)
{
    if (service == NULL) {
        return;
    }

    /* 外部测距链路已经按分米统一，进来后直接缓存。 */
    service->externalRangeDm = heightDm;
    service->hasExternalRange = true;
}

void HeightSourceService_UpdateFromPsdk(HeightSourceService *service, float relativeAltitudeM)
{
    uint16_t convertedHeightDm;

    if (service == NULL) {
        return;
    }

    /* 飞控订阅是米制浮点数，这里统一转成分米整数，便于和旧参数体系对齐。 */
    if (relativeAltitudeM <= 0.0f) {
        convertedHeightDm = 0U;
    } else {
        convertedHeightDm = (uint16_t) (relativeAltitudeM * 10.0f + 0.5f);
    }

    service->psdkHeightDm = convertedHeightDm;
    service->hasPsdkHeight = true;
}

uint16_t HeightSourceService_GetCurrentDm(const HeightSourceService *service)
{
    if (service == NULL) {
        return 0U;
    }

    /*
     * 当前没有做复杂优先级回退，只按“用户选中的来源”返回值。
     * 如果以后客户要求“主源失效时自动切备份源”，优先从这里补策略。
     */
    switch (service->selectedSource) {
        case YT_HEIGHT_SOURCE_PSDK_FC:
            return service->hasPsdkHeight ? service->psdkHeightDm : 0U;
        case YT_HEIGHT_SOURCE_EXTERNAL_RANGE:
            return service->hasExternalRange ? service->externalRangeDm : 0U;
        default:
            return service->hasExternalRange ? service->externalRangeDm : 0U;
    }
}
