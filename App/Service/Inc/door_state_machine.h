#pragma once

#include <stdbool.h>
#include <stdint.h>

#define YT_DOOR_COUNT_MAX 16U

typedef enum {
    YT_DOOR_STATE_CLOSED = 0,
    YT_DOOR_STATE_OPENING = 1
} YtDoorState;

typedef struct {
    YtDoorState state;
    uint16_t holdTicksRemaining;
} YtDoorSlot;

/**
 * @brief 16 仓投放状态机。
 *
 * 这个模块只回答一个问题：某个时刻哪些舱门应该开、哪些应该关。
 * 它不直接碰 PWM、不直接管 I2C，也不自己判断解锁是否合法。
 * 这样业务层、执行层和硬件层就被拆开了，和老项目相比更容易维护。
 */
typedef struct {
    YtDoorSlot doors[YT_DOOR_COUNT_MAX];
    uint8_t doorCount;
    uint8_t nextDoorIndex;
    uint16_t throwIntervalTicks;
    uint16_t openHoldTicks;
    uint16_t openAngleDeg;
    uint16_t closeAngleDeg;
    uint16_t intervalTicksRemaining;
    bool pendingSingleThrow;
    bool continuousThrowEnabled;
    bool emergencyStopActive;
} DoorStateMachine;

void DoorStateMachine_Init(DoorStateMachine *sm, uint8_t doorCount);
void DoorStateMachine_RequestSingleThrow(DoorStateMachine *sm);
void DoorStateMachine_RequestContinuousThrow(DoorStateMachine *sm, bool enabled);
void DoorStateMachine_RequestAllOpen(DoorStateMachine *sm);
void DoorStateMachine_RequestAllClose(DoorStateMachine *sm);
void DoorStateMachine_RequestEmergencyStop(DoorStateMachine *sm);
void DoorStateMachine_Tick10ms(DoorStateMachine *sm, uint32_t elapsedTicks);
bool DoorStateMachine_IsEmergencyStopActive(const DoorStateMachine *sm);
