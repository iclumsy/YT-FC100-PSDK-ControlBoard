#pragma once

#include <stddef.h>

#include "dji_widget.h"
#include "yt_control_types.h"

enum {
    YT_WIDGET_INDEX_UNLOCK = 0,
    YT_WIDGET_INDEX_SINGLE_THROW = 1,
    YT_WIDGET_INDEX_CONTINUOUS_THROW = 2,
    YT_WIDGET_INDEX_EMERGENCY_STOP = 3,
    YT_WIDGET_INDEX_ALL_OPEN = 4,
    YT_WIDGET_INDEX_ALL_CLOSE = 5,
    YT_WIDGET_INDEX_THROW_MODE = 6,
    YT_WIDGET_INDEX_HEIGHT_SOURCE = 7,
    YT_WIDGET_INDEX_BOMB_TYPE = 8,
    YT_WIDGET_INDEX_THROW_INTERVAL = 9,
    YT_WIDGET_INDEX_DETONATE_HEIGHT = 10,
    YT_WIDGET_INDEX_SAFE_DISTANCE = 11
};

/* 把 DJI Delivery App 的控件输入翻译成内部统一控制事件。 */
bool WidgetBridge_MapInput(E_DjiWidgetType type, uint32_t index, int32_t value, YtControlEvent *event);
/* 根据统一状态快照生成浮窗文本。 */
void WidgetBridge_FormatFloatingWindow(const YtStatusSnapshot *snapshot, char *out, size_t outLen);
