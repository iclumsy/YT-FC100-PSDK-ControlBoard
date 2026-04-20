#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    YT_HEIGHT_SOURCE_FIXED_TIME = 0,
    YT_HEIGHT_SOURCE_ALTITUDE_CALC = 1,
    YT_HEIGHT_SOURCE_EXTERNAL_RANGE = 2,
    YT_HEIGHT_SOURCE_PSDK_FC = 3
} YtHeightSourceKind;

/**
 * @brief 统一高度来源服务。
 *
 * 老项目里不同高度来源经常直接在业务里分支判断，
 * 新项目把“外部测距高度”和“飞控订阅高度”统一收口到这里，
 * 上层控制逻辑只需要问一句：当前生效高度是多少。
 */
typedef struct {
    YtHeightSourceKind selectedSource;
    uint16_t externalRangeDm;
    uint16_t psdkHeightDm;
    bool hasExternalRange;
    bool hasPsdkHeight;
} HeightSourceService;

/* 初始化高度来源状态。 */
void HeightSourceService_Init(HeightSourceService *service);
/* 选择当前要采用的高度来源。 */
void HeightSourceService_SetSource(HeightSourceService *service, YtHeightSourceKind source);
/* 更新来自外部激光/毫米波/串口高度源的数值。 */
void HeightSourceService_UpdateFromExternalRange(HeightSourceService *service, uint16_t heightDm);
/* 更新来自 DJI 飞控订阅的相对高度。 */
void HeightSourceService_UpdateFromPsdk(HeightSourceService *service, float relativeAltitudeM);
/* 读取当前生效高度，单位为分米。 */
uint16_t HeightSourceService_GetCurrentDm(const HeightSourceService *service);
