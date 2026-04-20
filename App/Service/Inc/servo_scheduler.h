#pragma once

#include <stdint.h>

#include "door_state_machine.h"

typedef struct {
    uint16_t channelPwm[YT_DOOR_COUNT_MAX];
} ServoOutputFrame;

uint16_t ServoScheduler_ConvertAngleToPwm(uint16_t angleDeg);
void ServoScheduler_BuildFrame(const DoorStateMachine *sm, ServoOutputFrame *frame);
