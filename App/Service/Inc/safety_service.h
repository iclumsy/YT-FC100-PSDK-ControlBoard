#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief 统一安全状态。
 *
 * 不管控制命令来自本地面板还是 DJI Delivery App，都要先看这一层。
 * 这里故意保持结构简单，既便于在 10 ms 控制任务里携带，也便于宿主测试直接验证。
 */
typedef struct {
    bool isUnlocked;
    bool isEmergencyStopActive;
    uint32_t unlockRemainingMs;
} YtSafetyState;

/* 生成默认安全状态。 */
YtSafetyState YtSafetyState_MakeDefaults(void);
/* 打开危险动作许可窗口。 */
void YtSafety_Unlock(YtSafetyState *state, uint32_t timeoutMs);
/* 推进解锁倒计时。 */
void YtSafety_TickMs(YtSafetyState *state, uint32_t elapsedMs);
/* 触发急停。 */
void YtSafety_EmergencyStop(YtSafetyState *state);
/* 判断当前是否允许执行危险动作。 */
bool YtSafety_CanExecuteDangerousAction(const YtSafetyState *state);
