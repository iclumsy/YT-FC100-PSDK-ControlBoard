#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define YT_AT24C02_IMAGE_SIZE_BYTES 64U

bool BspAt24c02_Read(uint16_t address, uint8_t *buffer, size_t length);
bool BspAt24c02_Write(uint16_t address, const uint8_t *buffer, size_t length);
