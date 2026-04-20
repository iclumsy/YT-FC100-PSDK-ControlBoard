#include "widget_bridge.h"

#include <stdio.h>
#include <string.h>

bool WidgetBridge_MapInput(E_DjiWidgetType type, uint32_t index, int32_t value, YtControlEvent *event)
{
    if (event == NULL) {
        return false;
    }

    /*
     * Widget 层只做“控件语义 -> 内部事件”的翻译。
     * 真正能不能执行、是否需要解锁、会不会急停，全部交给控制核心去判断。
     */
    event->type = YT_CONTROL_EVENT_NONE;
    event->value = value;

    switch (index) {
        case YT_WIDGET_INDEX_UNLOCK:
            if (type == DJI_WIDGET_TYPE_SWITCH) {
                event->type = YT_CONTROL_EVENT_UNLOCK;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_SINGLE_THROW:
            if (type == DJI_WIDGET_TYPE_BUTTON && value == DJI_WIDGET_BUTTON_STATE_PRESS_DOWN) {
                /* 按钮只响应按下沿，避免抬起时重复触发一次动作。 */
                event->type = YT_CONTROL_EVENT_SINGLE_THROW;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_CONTINUOUS_THROW:
            if (type == DJI_WIDGET_TYPE_SWITCH) {
                event->type = YT_CONTROL_EVENT_CONTINUOUS_THROW;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_EMERGENCY_STOP:
            if (type == DJI_WIDGET_TYPE_BUTTON && value == DJI_WIDGET_BUTTON_STATE_PRESS_DOWN) {
                event->type = YT_CONTROL_EVENT_EMERGENCY_STOP;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_ALL_OPEN:
            if (type == DJI_WIDGET_TYPE_BUTTON && value == DJI_WIDGET_BUTTON_STATE_PRESS_DOWN) {
                event->type = YT_CONTROL_EVENT_ALL_OPEN;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_ALL_CLOSE:
            if (type == DJI_WIDGET_TYPE_BUTTON && value == DJI_WIDGET_BUTTON_STATE_PRESS_DOWN) {
                event->type = YT_CONTROL_EVENT_ALL_CLOSE;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_THROW_MODE:
            if (type == DJI_WIDGET_TYPE_LIST) {
                event->type = YT_CONTROL_EVENT_SET_THROW_MODE;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_HEIGHT_SOURCE:
            if (type == DJI_WIDGET_TYPE_LIST) {
                event->type = YT_CONTROL_EVENT_SET_HEIGHT_SOURCE;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_BOMB_TYPE:
            if (type == DJI_WIDGET_TYPE_LIST) {
                event->type = YT_CONTROL_EVENT_SET_BOMB_TYPE;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_THROW_INTERVAL:
            if (type == DJI_WIDGET_TYPE_INT_INPUT_BOX) {
                event->type = YT_CONTROL_EVENT_SET_THROW_INTERVAL;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_DETONATE_HEIGHT:
            if (type == DJI_WIDGET_TYPE_INT_INPUT_BOX) {
                event->type = YT_CONTROL_EVENT_SET_DETONATE_HEIGHT;
                return true;
            }
            break;
        case YT_WIDGET_INDEX_SAFE_DISTANCE:
            if (type == DJI_WIDGET_TYPE_INT_INPUT_BOX) {
                event->type = YT_CONTROL_EVENT_SET_SAFE_DISTANCE;
                return true;
            }
            break;
        default:
            break;
    }

    return false;
}

void WidgetBridge_FormatFloatingWindow(const YtStatusSnapshot *snapshot, char *out, size_t outLen)
{
    const char *fault;

    if (out == NULL || outLen == 0U) {
        return;
    }

    if (snapshot == NULL) {
        snprintf(out, outLen, "PSDK:N/A");
        return;
    }

    /*
     * 浮窗文本刻意保持短格式，原因有两个：
     * 1. DJI 侧文本长度有限
     * 2. 飞手在作业时更需要一眼看到核心状态，而不是长段描述
     */
    fault = snapshot->recentFault[0] == '\0' ? "NONE" : snapshot->recentFault;

    snprintf(out,
             outLen,
             "PSDK:%s H:%u.%um T:%ums M:%u U:%s S:%s Door:%u F:%s",
             snapshot->psdkLinkConnected ? "OK" : "DOWN",
             snapshot->currentHeightDm / 10U,
             snapshot->currentHeightDm % 10U,
             snapshot->computedThrowTimeMs,
             snapshot->activeMode,
             snapshot->isUnlocked ? "ON" : "OFF",
             snapshot->isStopped ? "STOP" : (snapshot->isThrowing ? "RUN" : "IDLE"),
             snapshot->openDoorCount,
             fault);
}
