#include "psdk_fc_subscription_bridge.h"

#include <stddef.h>

void PsdkFcSubscriptionBridge_Init(PsdkFcSubscriptionBridge *bridge)
{
    if (bridge == NULL) {
        return;
    }

    /* 上电时先视为“还没收到飞控高度”，避免误用旧缓存。 */
    bridge->lastRelativeAltitudeDm = 0U;
    bridge->hasRelativeAltitude = false;
}

void PsdkFcSubscriptionBridge_OnRelativeAltitudeUpdate(PsdkFcSubscriptionBridge *bridge, float altitudeM)
{
    if (bridge == NULL) {
        return;
    }

    /* DJI 侧给的是米制浮点，这里统一转成分米整数，便于和旧参数体系对齐。 */
    if (altitudeM <= 0.0f) {
        bridge->lastRelativeAltitudeDm = 0U;
    } else {
        bridge->lastRelativeAltitudeDm = (uint16_t) (altitudeM * 10.0f + 0.5f);
    }

    bridge->hasRelativeAltitude = true;
}
