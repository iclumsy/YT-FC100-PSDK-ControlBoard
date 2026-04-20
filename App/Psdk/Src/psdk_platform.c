#include "psdk_platform.h"

#include <stddef.h>
#include <string.h>

void PsdkPlatform_Init(PsdkPlatformState *state)
{
    if (state == NULL) {
        return;
    }

    /*
     * 设备别名和序列号。生产时请改为每台设备的唯一编号。
     * 挂载位置固定为 E-Port Lite。
     */
    memset(state, 0, sizeof(*state));
    strcpy(state->alias, "YT-FC100-Control");
    strcpy(state->serialNumber, "YTFC100PSDK0001");
    state->mountPosition = DJI_MOUNT_POSITION_EXTENSION_LITE_PORT;
    state->isStarted = true;
}
