#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief 飞控订阅桥接状态。
 *
 * 这个结构只保存 DJI 飞控订阅链路里业务层真正关心的那部分数据，
 * 目的是不让上层控制逻辑直接依赖 DJI SDK 的原始类型和回调细节。
 */
typedef struct {
    uint16_t lastRelativeAltitudeDm;
    bool hasRelativeAltitude;
} PsdkFcSubscriptionBridge;

/* 初始化飞控订阅桥接状态。 */
void PsdkFcSubscriptionBridge_Init(PsdkFcSubscriptionBridge *bridge);
/* 收到飞控相对高度后，转换并缓存为分米单位。 */
void PsdkFcSubscriptionBridge_OnRelativeAltitudeUpdate(PsdkFcSubscriptionBridge *bridge, float altitudeM);
