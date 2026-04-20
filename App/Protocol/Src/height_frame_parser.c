#include "height_frame_parser.h"

/* 一些外部高度源使用简单 8 位累加校验，这里统一复用。 */
static uint8_t HeightFrameParser_Checksum8(const uint8_t *data, size_t count)
{
    uint8_t checksum = 0U;
    size_t index;

    for (index = 0U; index < count; ++index) {
        checksum = (uint8_t) (checksum + data[index]);
    }

    return checksum;
}

bool HeightFrameParser_ParseLaser(const uint8_t *data, size_t length, uint16_t *heightDm)
{
    uint16_t rawHeightTenthMeter;

    if (data == NULL || heightDm == NULL || length < 8U) {
        return false;
    }

    /*
     * 激光高度源当前按一类固定帧头格式识别。
     * 解析成功后统一转成分米，避免上层再到处做单位换算。
     */
    if (data[0] != 0x55U || data[1] != 0xAAU) {
        return false;
    }

    if (HeightFrameParser_Checksum8(data, 7U) != data[7]) {
        return false;
    }

    if (data[3] != 0x01U) {
        return false;
    }

    rawHeightTenthMeter = (uint16_t) (((uint16_t) data[5] << 8U) | (uint16_t) data[6]);
    *heightDm = rawHeightTenthMeter / 10U;
    return true;
}

bool HeightFrameParser_ParseMmWave(const uint8_t *data, size_t length, uint16_t *heightDm)
{
    uint16_t rawHeightCentimeter;

    if (data == NULL || heightDm == NULL || length < 8U) {
        return false;
    }

    /* 毫米波高度源当前不带单独校验位，先按固定报文头和长度字段识别。 */
    if (data[0] != 0xAAU || data[1] != 0xAAU) {
        return false;
    }

    if (data[2] != 0x0CU || data[3] != 0x07U) {
        return false;
    }

    rawHeightCentimeter = (uint16_t) (((uint16_t) data[6] << 8U) | (uint16_t) data[7]);
    *heightDm = rawHeightCentimeter / 10U;
    return true;
}

bool HeightFrameParser_ParseLegacyFlightSerial(const uint8_t *data, size_t length, uint16_t *heightDm)
{
    uint16_t rawHeightMeter;

    if (data == NULL || heightDm == NULL || length < 5U) {
        return false;
    }

    /*
     * 这里保留一条“历史飞控串口高度格式”兼容路径，
     * 目的是让新工程在过渡期也能接住现场旧设备输出。
     */
    if (data[0] != 0x59U || data[1] != 0x54U) {
        return false;
    }

    if (HeightFrameParser_Checksum8(data, 4U) != data[4]) {
        return false;
    }

    rawHeightMeter = (uint16_t) (((uint16_t) data[2] << 8U) | (uint16_t) data[3]);
    *heightDm = (uint16_t) (rawHeightMeter * 10U);
    return true;
}
