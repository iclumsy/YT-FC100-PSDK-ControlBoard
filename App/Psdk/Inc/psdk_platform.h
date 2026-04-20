#pragma once

#include "dji_typedef.h"

/**
 * @brief PSDK 平台基础状态。
 *
 * 当前阶段这里主要承载载荷别名、序列号、挂载位置和启动标记，
 * 后续真正接入 DJI Core 时，仍然建议继续把“和 DJI 平台绑定”的信息集中在这里。
 */
typedef struct {
    char alias[32];
    char serialNumber[32];
    E_DjiMountPosition mountPosition;
    bool isStarted;
} PsdkPlatformState;

/* 初始化 PSDK 平台基础信息。 */
void PsdkPlatform_Init(PsdkPlatformState *state);
