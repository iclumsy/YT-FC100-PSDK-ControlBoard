#include "status_service.h"

#include <stddef.h>
#include <string.h>

void StatusService_Init(StatusService *service)
{
    if (service == NULL) {
        return;
    }

    /*
     * 状态快照要尽量短小稳定，因为它后面既要供浮窗拼字符串，
     * 也可能用于本地显示和串口调试。这里先给故障字段一个明确默认值，
     * 避免上电初期看到空字符串。
     */
    memset(service, 0, sizeof(*service));
    strcpy(service->snapshot.recentFault, "NONE");
}

void StatusService_Update(StatusService *service,
                          const DoorStateMachine *doorStateMachine,
                          const YtSafetyState *safetyState,
                          uint16_t currentHeightDm,
                          uint16_t throwTimeMs,
                          bool psdkLinkConnected,
                          uint8_t activeMode)
{
    uint8_t openDoorCount = 0U;
    uint8_t doorIndex;

    if (service == NULL || doorStateMachine == NULL || safetyState == NULL) {
        return;
    }

    /*
     * 这里不重复保存整套复杂业务状态，而是抽取一份“对外说明系统当前情况”所需的最小快照。
     * 这样浮窗、本地显示和调试接口都能共享一套结果。
     */
    for (doorIndex = 0U; doorIndex < doorStateMachine->doorCount; ++doorIndex) {
        if (doorStateMachine->doors[doorIndex].state != YT_DOOR_STATE_CLOSED) {
            openDoorCount++;
        }
    }

    service->snapshot.psdkLinkConnected = psdkLinkConnected;
    service->snapshot.currentHeightDm = currentHeightDm;
    service->snapshot.computedThrowTimeMs = throwTimeMs;
    service->snapshot.activeMode = activeMode;
    service->snapshot.isUnlocked = safetyState->isUnlocked;
    service->snapshot.isThrowing = openDoorCount > 0U || doorStateMachine->continuousThrowEnabled;
    service->snapshot.isStopped = safetyState->isEmergencyStopActive;
    service->snapshot.openDoorCount = openDoorCount;

    if (safetyState->isEmergencyStopActive) {
        /* 当前先把急停视为最高优先级故障口径。 */
        strcpy(service->snapshot.recentFault, "ESTOP");
    } else {
        strcpy(service->snapshot.recentFault, "NONE");
    }
}

const YtStatusSnapshot *StatusService_GetSnapshot(const StatusService *service)
{
    if (service == NULL) {
        return NULL;
    }

    return &service->snapshot;
}
