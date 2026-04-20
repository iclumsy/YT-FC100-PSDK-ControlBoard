#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "door_state_machine.h"
#include "safety_service.h"
#include "yt_control_types.h"

typedef struct {
    YtStatusSnapshot snapshot;
} StatusService;

void StatusService_Init(StatusService *service);
void StatusService_Update(StatusService *service,
                          const DoorStateMachine *doorStateMachine,
                          const YtSafetyState *safetyState,
                          uint16_t currentHeightDm,
                          uint16_t throwTimeMs,
                          bool psdkLinkConnected,
                          uint8_t activeMode);
const YtStatusSnapshot *StatusService_GetSnapshot(const StatusService *service);
