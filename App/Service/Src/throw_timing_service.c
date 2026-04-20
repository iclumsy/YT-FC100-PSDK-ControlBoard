#include "throw_timing_service.h"

#include <math.h>
#include <stddef.h>

/*
 * 这里沿用自由落体近似模型来估算“从释放到到达起爆高度”所需时间，
 * 并减去绳长冗余带来的等效提前量。
 *
 * 对现场交付来说，这段算法最重要的不是公式多复杂，而是边界要稳：
 * - 当前高度低于起爆高度时直接返回 0
 * - 冗余补偿大到导致时间为负时也直接返回 0
 */
static uint16_t YtThrowTiming_CalculateHeightModelMs(double heightM,
                                                     uint16_t detonateHeightM,
                                                     uint16_t cableRedundancyCm)
{
    double effectiveHeightM;
    double redundancyHeightM;
    double dropTimeMs;

    if (heightM <= (double) detonateHeightM) {
        return 0U;
    }

    effectiveHeightM = heightM - (double) detonateHeightM;
    redundancyHeightM = (double) cableRedundancyCm / 100.0;
    dropTimeMs = 1000.0 * (sqrt((2.0 * effectiveHeightM) / 9.8) -
                           sqrt((2.0 * redundancyHeightM) / 9.8));

    if (dropTimeMs <= 0.0) {
        return 0U;
    }

    return (uint16_t) dropTimeMs;
}

uint16_t YtThrowTiming_CalculateMs(const YtThrowTimingInput *input)
{
    if (input == NULL) {
        return 0U;
    }

    /* 时间来源切换仍与旧参数语义保持一致，只是这里改成了更清晰的枚举分发。 */
    switch (input->timeSource) {
        case YT_THROW_TIMING_SOURCE_FIXED:
            return input->fixedThrowTimeMs;
        case YT_THROW_TIMING_SOURCE_HEIGHT_MODEL:
            return YtThrowTiming_CalculateHeightModelMs((double) input->throwHeightM,
                                                        input->detonateHeightM,
                                                        input->cableRedundancyCm);
        case YT_THROW_TIMING_SOURCE_LIVE_HEIGHT:
            return YtThrowTiming_CalculateHeightModelMs((double) input->liveHeightM,
                                                        input->detonateHeightM,
                                                        input->cableRedundancyCm);
        default:
            return 0U;
    }
}
