#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    YT_CONTROL_EVENT_NONE = 0,
    YT_CONTROL_EVENT_UNLOCK,
    YT_CONTROL_EVENT_SINGLE_THROW,
    YT_CONTROL_EVENT_CONTINUOUS_THROW,
    YT_CONTROL_EVENT_EMERGENCY_STOP,
    YT_CONTROL_EVENT_ALL_OPEN,
    YT_CONTROL_EVENT_ALL_CLOSE,
    YT_CONTROL_EVENT_SET_THROW_MODE,
    YT_CONTROL_EVENT_SET_HEIGHT_SOURCE,
    YT_CONTROL_EVENT_SET_BOMB_TYPE,
    YT_CONTROL_EVENT_SET_THROW_INTERVAL,
    YT_CONTROL_EVENT_SET_DETONATE_HEIGHT,
    YT_CONTROL_EVENT_SET_SAFE_DISTANCE
} YtControlEventType;

typedef struct {
    YtControlEventType type;
    int32_t value;
} YtControlEvent;

typedef struct {
    bool psdkLinkConnected;
    uint16_t currentHeightDm;
    uint16_t computedThrowTimeMs;
    uint8_t activeMode;
    bool isUnlocked;
    bool isThrowing;
    bool isStopped;
    uint8_t openDoorCount;
    char recentFault[32];
} YtStatusSnapshot;
