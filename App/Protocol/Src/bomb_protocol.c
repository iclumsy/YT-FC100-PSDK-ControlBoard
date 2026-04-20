#include "bomb_protocol.h"

#include <stddef.h>

/* 老协议的校验和规则很简单：对长度、源地址、命令和 2 字节数据求和。 */
static uint8_t BombProtocol_CalculateChecksum(const uint8_t *frame)
{
    uint8_t checksum = 0U;
    size_t index;

    for (index = 2U; index < 7U; ++index) {
        checksum = (uint8_t) (checksum + frame[index]);
    }

    return checksum;
}

static size_t BombProtocol_EncodeFrame(uint8_t source, uint8_t command, uint16_t value,
                                       uint8_t *out, size_t outLength)
{
    if (out == NULL || outLength < YT_BOMB_PROTOCOL_FRAME_SIZE) {
        return 0U;
    }

    /* 帧格式严格保持 8 字节，避免新控制板和旧灭火弹侧在边界上出现兼容性分歧。 */
    out[0] = YT_BOMB_PROTOCOL_HEADER_H;
    out[1] = YT_BOMB_PROTOCOL_HEADER_L;
    out[2] = 0x05U;
    out[3] = source;
    out[4] = command;
    out[5] = (uint8_t) (value >> 8U);
    out[6] = (uint8_t) (value & 0xFFU);
    out[7] = BombProtocol_CalculateChecksum(out);

    return YT_BOMB_PROTOCOL_FRAME_SIZE;
}

size_t BombProtocol_EncodeReadParam(uint8_t source, uint8_t command, uint16_t value,
                                    uint8_t *out, size_t outLength)
{
    return BombProtocol_EncodeFrame(source, command, value, out, outLength);
}

size_t BombProtocol_EncodeWriteParam(uint8_t source, uint8_t paramIndex, uint16_t value,
                                     uint8_t *out, size_t outLength)
{
    /* 老协议把“写参数”编码成 0x50 + 参数索引，这里完整保留这一习惯。 */
    return BombProtocol_EncodeFrame(source, (uint8_t) (0x50U + paramIndex), value, out, outLength);
}

size_t BombProtocol_EncodeHeightReport(uint8_t source, uint16_t heightDm,
                                       uint8_t *out, size_t outLength)
{
    return BombProtocol_EncodeFrame(source, 0x09U, heightDm, out, outLength);
}

bool BombProtocol_TryParse(const uint8_t *data, size_t length, BombProtocolFrame *frame)
{
    if (data == NULL || frame == NULL || length < YT_BOMB_PROTOCOL_FRAME_SIZE) {
        return false;
    }

    /* 先做最便宜的固定字段检查，确认不像目标协议就尽快返回。 */
    if (data[0] != YT_BOMB_PROTOCOL_HEADER_H || data[1] != YT_BOMB_PROTOCOL_HEADER_L) {
        return false;
    }

    if (data[2] != 0x05U) {
        return false;
    }

    if (BombProtocol_CalculateChecksum(data) != data[7]) {
        return false;
    }

    /* 只有校验通过后才输出结构化结果，避免业务层看到半真半假的脏数据。 */
    frame->payloadLength = data[2];
    frame->source = data[3];
    frame->command = data[4];
    frame->value = (uint16_t) (((uint16_t) data[5] << 8U) | (uint16_t) data[6]);
    frame->checksum = data[7];
    return true;
}
