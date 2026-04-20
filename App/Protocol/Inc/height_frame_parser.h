#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool HeightFrameParser_ParseLaser(const uint8_t *data, size_t length, uint16_t *heightDm);
bool HeightFrameParser_ParseMmWave(const uint8_t *data, size_t length, uint16_t *heightDm);
bool HeightFrameParser_ParseLegacyFlightSerial(const uint8_t *data, size_t length, uint16_t *heightDm);
