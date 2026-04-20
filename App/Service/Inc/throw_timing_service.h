#pragma once

#include <stdint.h>

typedef enum {
    YT_THROW_TIMING_SOURCE_FIXED = 0,
    YT_THROW_TIMING_SOURCE_HEIGHT_MODEL = 1,
    YT_THROW_TIMING_SOURCE_LIVE_HEIGHT = 2
} YtThrowTimingSource;

/**
 * @brief 投放时间计算输入。
 *
 * 这里保留的是旧工程里的核心语义，而不是旧工程里的写法：
 * 固定时间、高度模型、实时高度三条路径仍然都在。
 */
typedef struct {
    YtThrowTimingSource timeSource;
    uint16_t fixedThrowTimeMs;
    uint16_t throwHeightM;
    uint16_t detonateHeightM;
    uint16_t cableRedundancyCm;
    float liveHeightM;
} YtThrowTimingInput;

/* 根据当前时间来源和参数计算投放时间，单位毫秒。 */
uint16_t YtThrowTiming_CalculateMs(const YtThrowTimingInput *input);
