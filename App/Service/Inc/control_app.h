#pragma once

#include <stddef.h>
#include <stdint.h>

#include "bomb_link_service.h"
#include "bomb_protocol.h"
#include "door_state_machine.h"
#include "height_source_service.h"
#include "psdk_fc_subscription_bridge.h"
#include "safety_service.h"
#include "status_service.h"
#include "throw_timing_service.h"
#include "yt_control_types.h"
#include "yt_parameters.h"

#define YT_CONTROL_EVENT_QUEUE_CAPACITY 8U

/**
 * @brief 控制核心对外暴露的状态与待发送数据。
 *
 * `snapshot` 负责给本地显示、浮窗和调试口提供统一口径的当前状态；
 * `pendingBombFrame` 则保留一个“本周期需要发给灭火弹侧”的协议帧缓存，
 * 这样通信层和业务层就不用互相穿插依赖。
 */
typedef struct {
    YtStatusSnapshot snapshot;
    uint8_t pendingBombFrame[YT_BOMB_PROTOCOL_FRAME_SIZE];
    size_t pendingBombFrameLen;
} ControlAppStatus;

/**
 * @brief 控制板业务核心。
 *
 * 如果把整个项目比作一台设备，这个结构就是“总控制器”：
 * - 接收来自 Widget、本地面板和外部串口的输入
 * - 维护参数、安全状态、舱门状态和高度来源
 * - 统一生成对外可见状态和待发送协议帧
 *
 * 这样做的目的，是把老项目里散落在各处的业务判断统一收口，
 * 后面不论控制入口来自哪里，最终都走同一套逻辑。
 */
typedef struct {
    /* 保留老控制板的 32 x uint16_t 参数模型，并继续兼容 EEPROM 镜像。 */
    YtParameters parameters;
    /* 解锁、急停、危险动作许可都集中放在这里，不让入口层自己判。 */
    YtSafetyState safetyState;
    /* 舱门投放状态机，只关心“哪个门何时开关”，不直接碰底层 PWM。 */
    DoorStateMachine doorStateMachine;
    /* 汇总外部测距、飞控高度等不同来源，供投放计算统一取值。 */
    HeightSourceService heightSourceService;
    /* PSDK 飞控订阅桥接状态，后续接正式 DJI Core 时继续沿用。 */
    PsdkFcSubscriptionBridge psdkBridge;
    /* 保存灭火弹侧最近一次上报的状态。 */
    YtBombStatus bombStatus;
    /* 统一生成状态快照，供浮窗和本地显示共用。 */
    StatusService statusService;
    /* 所有控制入口最终都先进事件队列，避免回调里直接驱动执行机构。 */
    YtControlEvent eventQueue[YT_CONTROL_EVENT_QUEUE_CAPACITY];
    uint8_t eventHead;
    uint8_t eventTail;
    uint8_t eventCount;
    /* 收到飞控高度后标记为在线，用于浮窗和诊断。 */
    bool psdkLinkConnected;
    ControlAppStatus status;
} ControlApp;

/* 创建一套可直接运行的默认业务状态。 */
void ControlApp_Init(ControlApp *app);
/* 当参数从 EEPROM 或其他入口恢复后，把缓存配置重新同步进各子模块。 */
void ControlApp_SyncConfiguration(ControlApp *app);
/* 提交一个内部控制事件，等待 10 ms 控制心跳统一处理。 */
void ControlApp_SubmitEvent(ControlApp *app, YtControlEvent event);
/* 控制核心 10 ms 周期入口。 */
void ControlApp_Tick10ms(ControlApp *app, uint32_t tickCount);
/* 处理来自灭火弹串口的原始字节流。 */
void ControlApp_OnBombBytes(ControlApp *app, const uint8_t *data, size_t len);
/* 处理来自外部测距或高度串口的原始字节流。 */
void ControlApp_OnRangeBytes(ControlApp *app, const uint8_t *data, size_t len);
/* 处理来自飞控订阅的相对高度。 */
void ControlApp_OnPsdkHeight(ControlApp *app, float relativeAltitudeM);
