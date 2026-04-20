#include "door_state_machine.h"

#include <stddef.h>

/* 统一把所有舱门拉回关闭态，供复位、急停和初始化复用。 */
static void DoorStateMachine_CloseAll(DoorStateMachine *sm)
{
    uint8_t index;

    if (sm == NULL) {
        return;
    }

    for (index = 0U; index < sm->doorCount; ++index) {
        sm->doors[index].state = YT_DOOR_STATE_CLOSED;
        sm->doors[index].holdTicksRemaining = 0U;
    }
}

static void DoorStateMachine_OpenDoor(DoorStateMachine *sm, uint8_t index)
{
    if (sm == NULL || index >= sm->doorCount) {
        return;
    }

    /*
     * 状态机里把“开门”视作一个有保持时间的窗口。
     * 这里先把状态置为打开，再由周期心跳慢慢把保持时间减到 0，届时自动关门。
     */
    sm->doors[index].state = YT_DOOR_STATE_OPENING;
    sm->doors[index].holdTicksRemaining = sm->openHoldTicks;
}

/* 单发/连发最终都会落到“按顺序打开下一门”这个公共动作上。 */
static void DoorStateMachine_OpenNextDoor(DoorStateMachine *sm)
{
    uint8_t doorIndex;

    if (sm == NULL || sm->doorCount == 0U) {
        return;
    }

    /*
     * `nextDoorIndex` 按环形递增，等价于老项目里“门号轮转推进”的做法，
     * 但现在改成了更容易看懂的统一入口。
     */
    doorIndex = sm->nextDoorIndex;
    DoorStateMachine_OpenDoor(sm, doorIndex);
    sm->nextDoorIndex = (uint8_t) ((doorIndex + 1U) % sm->doorCount);
    sm->intervalTicksRemaining = sm->throwIntervalTicks;
}

void DoorStateMachine_Init(DoorStateMachine *sm, uint8_t doorCount)
{
    uint8_t normalizedDoorCount = doorCount;

    if (sm == NULL) {
        return;
    }

    /* 对外允许传入门数量，但内部仍限制在 16 仓上限，避免越界。 */
    if (normalizedDoorCount > YT_DOOR_COUNT_MAX) {
        normalizedDoorCount = YT_DOOR_COUNT_MAX;
    }

    sm->doorCount = normalizedDoorCount;
    sm->nextDoorIndex = 0U;
    sm->throwIntervalTicks = 30U;
    sm->openHoldTicks = 30U;
    sm->openAngleDeg = 120U;
    sm->closeAngleDeg = 6U;
    sm->intervalTicksRemaining = 0U;
    sm->pendingSingleThrow = false;
    sm->continuousThrowEnabled = false;
    sm->emergencyStopActive = false;

    DoorStateMachine_CloseAll(sm);
}

void DoorStateMachine_RequestSingleThrow(DoorStateMachine *sm)
{
    if (sm == NULL || sm->emergencyStopActive) {
        return;
    }

    /* 单发不是立即执行，而是挂一个待执行标志，统一在 10 ms 心跳里推进。 */
    sm->pendingSingleThrow = true;
}

void DoorStateMachine_RequestContinuousThrow(DoorStateMachine *sm, bool enabled)
{
    if (sm == NULL || sm->emergencyStopActive) {
        return;
    }

    /* 连发模式本质上是“允许状态机在间隔到期后不断打开下一门”。 */
    sm->continuousThrowEnabled = enabled;
}

void DoorStateMachine_RequestAllOpen(DoorStateMachine *sm)
{
    uint8_t index;

    if (sm == NULL) {
        return;
    }

    /*
     * 全开属于人工强制动作，所以要清掉单发/连发相关的节拍状态，
     * 避免“全开之后又接着按连发节奏推进”这种难解释的行为。
     */
    sm->pendingSingleThrow = false;
    sm->continuousThrowEnabled = false;
    sm->intervalTicksRemaining = 0U;

    for (index = 0U; index < sm->doorCount; ++index) {
        DoorStateMachine_OpenDoor(sm, index);
    }
}

void DoorStateMachine_RequestAllClose(DoorStateMachine *sm)
{
    if (sm == NULL) {
        return;
    }

    /* 全关/复位的语义是“清空所有动作节奏并回到安全闭合态”。 */
    sm->pendingSingleThrow = false;
    sm->continuousThrowEnabled = false;
    sm->intervalTicksRemaining = 0U;
    DoorStateMachine_CloseAll(sm);
}

void DoorStateMachine_RequestEmergencyStop(DoorStateMachine *sm)
{
    if (sm == NULL) {
        return;
    }

    /*
     * 急停一旦置位，状态机会直接锁住，后续普通请求不再生效。
     * 是否允许从急停恢复，应交给更上层的安全流程明确控制。
     */
    sm->emergencyStopActive = true;
    sm->pendingSingleThrow = false;
    sm->continuousThrowEnabled = false;
    sm->intervalTicksRemaining = 0U;
    DoorStateMachine_CloseAll(sm);
}

void DoorStateMachine_Tick10ms(DoorStateMachine *sm, uint32_t elapsedTicks)
{
    uint32_t tick;
    uint8_t doorIndex;

    if (sm == NULL || sm->emergencyStopActive) {
        return;
    }

    /*
     * 状态机按 10 ms 为最小时间粒度推进：
     * - 先处理已打开舱门的保持时间
     * - 再处理发射间隔倒计时
     * - 最后判断是否该触发下一次开门
     *
     * 这种顺序比较适合交付解释，因为“先收尾旧动作，再启动新动作”更符合直觉。
     */
    for (tick = 0U; tick < elapsedTicks; ++tick) {
        for (doorIndex = 0U; doorIndex < sm->doorCount; ++doorIndex) {
            if (sm->doors[doorIndex].holdTicksRemaining > 0U) {
                sm->doors[doorIndex].holdTicksRemaining--;
                if (sm->doors[doorIndex].holdTicksRemaining == 0U) {
                    /* 保持时间走完后自动归位，不需要上层再次补一条关门命令。 */
                    sm->doors[doorIndex].state = YT_DOOR_STATE_CLOSED;
                }
            }
        }

        if (sm->intervalTicksRemaining > 0U) {
            sm->intervalTicksRemaining--;
        }

        if (sm->pendingSingleThrow && sm->intervalTicksRemaining == 0U) {
            sm->pendingSingleThrow = false;
            DoorStateMachine_OpenNextDoor(sm);
            continue;
        }

        if (sm->continuousThrowEnabled && sm->intervalTicksRemaining == 0U) {
            DoorStateMachine_OpenNextDoor(sm);
        }
    }
}

bool DoorStateMachine_IsEmergencyStopActive(const DoorStateMachine *sm)
{
    if (sm == NULL) {
        return false;
    }

    return sm->emergencyStopActive;
}
