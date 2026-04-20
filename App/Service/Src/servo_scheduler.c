#include "servo_scheduler.h"

#include <stddef.h>

/*
 * 这是沿用老控制板舵机接线习惯整理出来的 PCA9685 通道映射表。
 * 上层业务始终只看“逻辑仓门序号”，真正接到哪一路 PWM 由这里统一决定。
 * 如果后续现场重新排线，优先改这里，不要去改上层投放逻辑。
 */
static const uint8_t kYtDoorChannelMap[YT_DOOR_COUNT_MAX] = {
    0U, 15U, 1U, 14U, 2U, 13U, 3U, 12U,
    7U, 8U, 11U, 4U, 10U, 5U, 9U, 6U
};

uint16_t ServoScheduler_ConvertAngleToPwm(uint16_t angleDeg)
{
    /*
     * 这条近似换算延续了老项目中“角度到 PWM 脉宽”的经验标定思路。
     * 真正上机构时仍要结合机械限位校一次，但统一公式收口后，业务层就不必关心底层刻度。
     */
    return (uint16_t) (102U + ((angleDeg * 23U) / 10U));
}

void ServoScheduler_BuildFrame(const DoorStateMachine *sm, ServoOutputFrame *frame)
{
    uint8_t index;

    if (sm == NULL || frame == NULL) {
        return;
    }

    /* 先全部按关闭角铺一遍，确保未使用的通道和未打开的舱门都落在安全值。 */
    for (index = 0U; index < YT_DOOR_COUNT_MAX; ++index) {
        frame->channelPwm[index] = ServoScheduler_ConvertAngleToPwm(sm->closeAngleDeg);
    }

    for (index = 0U; index < sm->doorCount; ++index) {
        /* 状态机只告诉我们门开没开，真正输出哪一路 PWM 由调度层统一转换。 */
        uint16_t angle = sm->doors[index].state == YT_DOOR_STATE_CLOSED ?
                         sm->closeAngleDeg : sm->openAngleDeg;
        frame->channelPwm[kYtDoorChannelMap[index]] = ServoScheduler_ConvertAngleToPwm(angle);
    }
}
