#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define YT_BOMB_PROTOCOL_HEADER_H 0x59U
#define YT_BOMB_PROTOCOL_HEADER_L 0x54U
#define YT_BOMB_PROTOCOL_FRAME_SIZE 8U

/**
 * @brief 灭火弹侧 8 字节协议帧解析结果。
 *
 * 这里的协议头固定保持为 `0x59 0x54`，这是本次重构的重要兼容边界之一。
 * 业务层只拿这个结构体，不直接碰原始字节，便于确保“协议不变、实现可重构”。
 */
typedef struct {
    uint8_t payloadLength;
    uint8_t source;
    uint8_t command;
    uint16_t value;
    uint8_t checksum;
} BombProtocolFrame;

/* 编码读取型命令，通常用于向灭火弹侧查询参数或状态。 */
size_t BombProtocol_EncodeReadParam(uint8_t source, uint8_t command, uint16_t value,
                                    uint8_t *out, size_t outLength);
/* 按老协议约定，把参数索引映射到写命令后编码输出。 */
size_t BombProtocol_EncodeWriteParam(uint8_t source, uint8_t paramIndex, uint16_t value,
                                     uint8_t *out, size_t outLength);
/* 把当前高度回报给灭火弹侧。 */
size_t BombProtocol_EncodeHeightReport(uint8_t source, uint16_t heightDm,
                                       uint8_t *out, size_t outLength);
/* 尝试解析一帧灭火弹协议，成功则输出结构化结果。 */
bool BombProtocol_TryParse(const uint8_t *data, size_t length, BombProtocolFrame *frame);
