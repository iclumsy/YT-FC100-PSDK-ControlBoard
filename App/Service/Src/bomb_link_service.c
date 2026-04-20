#include "bomb_link_service.h"

bool BombLinkService_PreparePeriodicCommand(const YtControlSnapshot *snapshot,
                                            uint8_t *out, size_t *outLength)
{
    size_t encodedLength;

    if (snapshot == NULL || out == NULL || outLength == NULL) {
        return false;
    }

    /*
     * 这里保留的是“按当前控制快照定期回报高度”的链路。
     * 业务层只告诉链路层：有没有需要回报的高度、当前源地址是多少。
     * 至于最终怎么编码成协议帧，由协议模块负责。
     */
    if (!snapshot->hasHeightReport) {
        *outLength = 0U;
        return false;
    }

    encodedLength = BombProtocol_EncodeHeightReport(snapshot->source,
                                                    snapshot->currentHeightDm,
                                                    out,
                                                    YT_BOMB_PROTOCOL_FRAME_SIZE);
    if (encodedLength == 0U) {
        *outLength = 0U;
        return false;
    }

    *outLength = encodedLength;
    return true;
}

bool BombLinkService_HandleIncomingFrame(const BombProtocolFrame *frame, YtBombStatus *status)
{
    if (frame == NULL || status == NULL) {
        return false;
    }

    /* 当前先保留最近一帧摘要，便于状态显示和后续诊断继续扩展。 */
    status->lastSource = frame->source;
    status->lastCommand = frame->command;
    status->lastValue = frame->value;
    status->lastFrameWasRead = frame->command >= 0x10U && frame->command <= 0x4FU;
    status->lastFrameWasWrite = frame->command >= 0x50U && frame->command <= 0x8FU;

    return true;
}
