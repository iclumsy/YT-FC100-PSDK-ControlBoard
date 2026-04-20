#pragma once

#include <stdbool.h>

#include "dji_typedef.h"

typedef struct {
    bool highPowerRequested;
    bool mountReady;
    E_DjiMountPosition mountPosition;
} PsdkPowerServiceState;

void PsdkPowerService_RequestHighPower(bool enable);
void PsdkPowerService_UpdateMountState(void);
const PsdkPowerServiceState *PsdkPowerService_GetState(void);
