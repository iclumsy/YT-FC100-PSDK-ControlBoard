#include "safety_service.h"

#include <stddef.h>

YtSafetyState YtSafetyState_MakeDefaults(void)
{
    YtSafetyState state;

    /* 默认上电一定是锁定、未急停、无解锁剩余时间。 */
    state.isUnlocked = false;
    state.isEmergencyStopActive = false;
    state.unlockRemainingMs = 0U;
    return state;
}

void YtSafety_Unlock(YtSafetyState *state, uint32_t timeoutMs)
{
    if (state == NULL) {
        return;
    }

    /*
     * 解锁是一个有时效的危险动作许可窗口。
     * 一旦重新解锁，会顺便清除急停锁定，具体是否允许这么做由上层流程决定。
     */
    state->isUnlocked = true;
    state->isEmergencyStopActive = false;
    state->unlockRemainingMs = timeoutMs;
}

void YtSafety_TickMs(YtSafetyState *state, uint32_t elapsedMs)
{
    if (state == NULL || !state->isUnlocked) {
        return;
    }

    /* 只有处于解锁态才需要推进倒计时。 */
    if (elapsedMs >= state->unlockRemainingMs) {
        state->isUnlocked = false;
        state->unlockRemainingMs = 0U;
        return;
    }

    state->unlockRemainingMs -= elapsedMs;
}

void YtSafety_EmergencyStop(YtSafetyState *state)
{
    if (state == NULL) {
        return;
    }

    /* 急停的语义是立即取消所有危险动作许可，并进入停止态。 */
    state->isEmergencyStopActive = true;
    state->isUnlocked = false;
    state->unlockRemainingMs = 0U;
}

bool YtSafety_CanExecuteDangerousAction(const YtSafetyState *state)
{
    if (state == NULL) {
        return false;
    }

    /* 只有“已解锁且未急停”时，才允许进入开舱门、投放等危险动作。 */
    return state->isUnlocked && !state->isEmergencyStopActive;
}
