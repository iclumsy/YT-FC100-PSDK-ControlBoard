#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bomb_protocol.h"

/**
 * @brief 生成灭火弹侧回报帧所需的最小控制快照。
 */
typedef struct {
    uint8_t source;
    uint16_t currentHeightDm;
    bool hasHeightReport;
} YtControlSnapshot;

/**
 * @brief 灭火弹侧最近一帧的轻量状态摘要。
 */
typedef struct {
    uint8_t lastSource;
    uint8_t lastCommand;
    uint16_t lastValue;
    bool lastFrameWasWrite;
    bool lastFrameWasRead;
} YtBombStatus;

/* 根据控制快照生成一帧周期性回报命令。 */
bool BombLinkService_PreparePeriodicCommand(const YtControlSnapshot *snapshot,
                                            uint8_t *out, size_t *outLength);
/* 处理已解析完成的灭火弹协议帧，并更新最近状态摘要。 */
bool BombLinkService_HandleIncomingFrame(const BombProtocolFrame *frame, YtBombStatus *status);
