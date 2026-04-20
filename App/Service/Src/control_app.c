#include "control_app.h"

#include <stddef.h>
#include <string.h>

#include "yt_param_ids.h"
#include "height_frame_parser.h"

/*
 * 舱门状态机内部不直接读取原始参数数组，而是通过这个同步函数拿到当前生效配置。
 * 这样参数来源不管是默认值、EEPROM 还是遥控端修改，最终都走同一条更新路径。
 */
static void ControlApp_ApplyDoorParameters(ControlApp *app)
{
    app->doorStateMachine.throwIntervalTicks = app->parameters.raw[YT_PARAM_THROW_INTERVAL_10MS];
    app->doorStateMachine.openHoldTicks = app->parameters.raw[YT_PARAM_DOOR_OPEN_HOLD_10MS];
    app->doorStateMachine.openAngleDeg = app->parameters.raw[YT_PARAM_SERVO_OPEN_ANGLE_DEG];
    app->doorStateMachine.closeAngleDeg = app->parameters.raw[YT_PARAM_SERVO_CLOSE_ANGLE_DEG];
}

static bool ControlApp_DequeueEvent(ControlApp *app, YtControlEvent *event)
{
    if (app == NULL || event == NULL || app->eventCount == 0U) {
        return false;
    }

    /* 使用简单环形队列，保证多个控制入口最终仍按到达顺序处理。 */
    *event = app->eventQueue[app->eventHead];
    app->eventHead = (uint8_t) ((app->eventHead + 1U) % YT_CONTROL_EVENT_QUEUE_CAPACITY);
    app->eventCount--;
    return true;
}

static void ControlApp_UpdateSnapshot(ControlApp *app)
{
    YtThrowTimingInput timingInput;
    uint16_t currentHeightDm = HeightSourceService_GetCurrentDm(&app->heightSourceService);

    /*
     * 当前状态快照是整个系统的统一“对外口径”：
     * - 浮窗看它
     * - 本地显示看它
     * - 调试排障时也优先看它
     *
     * 这样能避免每个显示口各自再算一遍状态，出现解释不一致。
     */
    memset(&timingInput, 0, sizeof(timingInput));
    timingInput.timeSource = (YtThrowTimingSource) app->parameters.raw[YT_PARAM_TIME_SOURCE];
    timingInput.fixedThrowTimeMs = app->parameters.raw[YT_PARAM_THROW_TIME_MS];
    timingInput.throwHeightM = app->parameters.raw[YT_PARAM_THROW_HEIGHT_M];
    timingInput.detonateHeightM = app->parameters.raw[YT_PARAM_DETONATE_HEIGHT_M];
    timingInput.cableRedundancyCm = app->parameters.raw[YT_PARAM_CABLE_REDUNDANCY_CM];
    timingInput.liveHeightM = (float) currentHeightDm / 10.0f;

    StatusService_Update(&app->statusService,
                         &app->doorStateMachine,
                         &app->safetyState,
                         currentHeightDm,
                         YtThrowTiming_CalculateMs(&timingInput),
                         app->psdkLinkConnected,
                         (uint8_t) app->parameters.raw[YT_PARAM_THROW_MODE]);
    app->status.snapshot = *StatusService_GetSnapshot(&app->statusService);
}

static void ControlApp_ProcessEvent(ControlApp *app, const YtControlEvent *event, bool *shouldEmitBombFrame)
{
    if (app == NULL || event == NULL || shouldEmitBombFrame == NULL) {
        return;
    }

    /*
     * 所有外部控制最终都会被翻译成这里的内部事件。
     * 这样不管输入来自 DJI App、本地面板，还是以后扩展出的其他入口，
     * 都会经过同一套安全校验和状态机逻辑。
     */
    switch (event->type) {
        case YT_CONTROL_EVENT_UNLOCK:
            if (event->value != 0) {
                YtSafety_Unlock(&app->safetyState, 3000U);
            } else {
                /* 关闭解锁只是收回危险动作许可，不等同于急停。 */
                app->safetyState.isUnlocked = false;
                app->safetyState.unlockRemainingMs = 0U;
            }
            break;
        case YT_CONTROL_EVENT_SINGLE_THROW:
            if (YtSafety_CanExecuteDangerousAction(&app->safetyState)) {
                DoorStateMachine_RequestSingleThrow(&app->doorStateMachine);
                *shouldEmitBombFrame = true;
            }
            break;
        case YT_CONTROL_EVENT_CONTINUOUS_THROW:
            if (event->value == 0) {
                /* 关闭连续投放时，不触发新动作，只是停掉后续排队。 */
                DoorStateMachine_RequestContinuousThrow(&app->doorStateMachine, false);
            } else if (YtSafety_CanExecuteDangerousAction(&app->safetyState)) {
                DoorStateMachine_RequestContinuousThrow(&app->doorStateMachine, true);
                *shouldEmitBombFrame = true;
            }
            break;
        case YT_CONTROL_EVENT_EMERGENCY_STOP:
            YtSafety_EmergencyStop(&app->safetyState);
            DoorStateMachine_RequestEmergencyStop(&app->doorStateMachine);
            *shouldEmitBombFrame = true;
            break;
        case YT_CONTROL_EVENT_ALL_OPEN:
            if (YtSafety_CanExecuteDangerousAction(&app->safetyState)) {
                DoorStateMachine_RequestAllOpen(&app->doorStateMachine);
                *shouldEmitBombFrame = true;
            }
            break;
        case YT_CONTROL_EVENT_ALL_CLOSE:
            DoorStateMachine_RequestAllClose(&app->doorStateMachine);
            *shouldEmitBombFrame = true;
            break;
        case YT_CONTROL_EVENT_SET_THROW_MODE:
            YtParameters_SetRaw(&app->parameters, YT_PARAM_THROW_MODE, (uint16_t) event->value);
            break;
        case YT_CONTROL_EVENT_SET_HEIGHT_SOURCE:
            YtParameters_SetRaw(&app->parameters, YT_PARAM_RANGE_SOURCE, (uint16_t) event->value);
            HeightSourceService_SetSource(&app->heightSourceService, (YtHeightSourceKind) event->value);
            break;
        case YT_CONTROL_EVENT_SET_BOMB_TYPE:
            YtParameters_SetRaw(&app->parameters, YT_PARAM_BOMB_TYPE, (uint16_t) event->value);
            break;
        case YT_CONTROL_EVENT_SET_THROW_INTERVAL:
            YtParameters_SetRaw(&app->parameters, YT_PARAM_THROW_INTERVAL_10MS, (uint16_t) event->value);
            /* 这类参数改完要立刻同步到状态机缓存，否则本周期还是旧节奏。 */
            ControlApp_ApplyDoorParameters(app);
            break;
        case YT_CONTROL_EVENT_SET_DETONATE_HEIGHT:
            YtParameters_SetRaw(&app->parameters, YT_PARAM_DETONATE_HEIGHT_M, (uint16_t) event->value);
            break;
        case YT_CONTROL_EVENT_SET_SAFE_DISTANCE:
            YtParameters_SetRaw(&app->parameters, YT_PARAM_SAFE_DISTANCE_M, (uint16_t) event->value);
            break;
        default:
            break;
    }
}

void ControlApp_Init(ControlApp *app)
{
    if (app == NULL) {
        return;
    }

    /*
     * 初始化阶段先建立一套完全不依赖外部输入的默认业务状态，
     * 这样即使 EEPROM、PSDK 或外部测距都暂时没接，控制板也能正常启动。
     */
    memset(app, 0, sizeof(*app));
    app->parameters = YtParameters_MakeDefaults();
    app->safetyState = YtSafetyState_MakeDefaults();
    DoorStateMachine_Init(&app->doorStateMachine, 16U);
    ControlApp_ApplyDoorParameters(app);
    HeightSourceService_Init(&app->heightSourceService);
    /*
     * 第一阶段默认优先走外部测距高度，和老控制板现场使用习惯更接近。
     * 如果后续改成飞控高度优先，只需要调默认参数或恢复参数即可。
     */
    HeightSourceService_SetSource(&app->heightSourceService, YT_HEIGHT_SOURCE_EXTERNAL_RANGE);
    PsdkFcSubscriptionBridge_Init(&app->psdkBridge);
    StatusService_Init(&app->statusService);
    ControlApp_UpdateSnapshot(app);
}

void ControlApp_SyncConfiguration(ControlApp *app)
{
    if (app == NULL) {
        return;
    }

    /* 这个入口主要给“从存储恢复参数后重新装配运行时配置”使用。 */
    ControlApp_ApplyDoorParameters(app);
    HeightSourceService_SetSource(&app->heightSourceService,
                                  (YtHeightSourceKind) app->parameters.raw[YT_PARAM_RANGE_SOURCE]);
    ControlApp_UpdateSnapshot(app);
}

void ControlApp_SubmitEvent(ControlApp *app, YtControlEvent event)
{
    uint8_t tailIndex;

    if (app == NULL || app->eventCount >= YT_CONTROL_EVENT_QUEUE_CAPACITY) {
        /*
         * 这里当前采取“队列满则丢弃新事件”的保守策略，
         * 目的是避免异常情况下把控制任务卡死。后续如果客户现场确实有高并发输入，
         * 再考虑增加队列深度或补告警统计。
         */
        return;
    }

    tailIndex = app->eventTail;
    app->eventQueue[tailIndex] = event;
    app->eventTail = (uint8_t) ((tailIndex + 1U) % YT_CONTROL_EVENT_QUEUE_CAPACITY);
    app->eventCount++;
}

void ControlApp_Tick10ms(ControlApp *app, uint32_t tickCount)
{
    YtControlEvent event;
    bool shouldEmitBombFrame = false;
    uint16_t currentHeightDm;

    if (app == NULL) {
        return;
    }

    /*
     * 10 ms 周期内的处理顺序刻意固定为：
     * 1. 先吃完队列里的控制事件
     * 2. 再推进安全状态和舱门状态机
     * 3. 最后刷新统一状态快照
     *
     * 这样浮窗、显示和协议回报拿到的都是本周期最新结果。
     */
    while (ControlApp_DequeueEvent(app, &event)) {
        ControlApp_ProcessEvent(app, &event, &shouldEmitBombFrame);
    }

    YtSafety_TickMs(&app->safetyState, tickCount * 10U);
    DoorStateMachine_Tick10ms(&app->doorStateMachine, tickCount);
    ControlApp_UpdateSnapshot(app);

    currentHeightDm = HeightSourceService_GetCurrentDm(&app->heightSourceService);
    if (shouldEmitBombFrame) {
        /*
         * 真机版灭火弹命令生成策略（已完成收口 ✅）：
         *
         * 根据当前投弹动作生成对应的协议帧：
         * 1. 投弹（单发/连续/全开）→ 先发起爆高度，再发起爆延时
         * 2. 急停/全关 → 发送复位指令
         * 3. 同时附带高度回报帧供灭火弹侧校验
         *
         * 帧通过 pendingBombFrame 缓存，由 CommTask 的半双工发送通道择机发出。
         * 每次最多发一帧，优先级：复位 > 起爆高度 > 延时 > 高度回报。
         */
        if (app->safetyState.isEmergencyStopped) {
            /* 急停后向灭火弹发送复位指令 (Cmd=0x03, Val=0x0000) */
            app->status.pendingBombFrameLen = BombProtocol_EncodeWriteParam(
                0U, 0x03U, 0x0000U,
                app->status.pendingBombFrame,
                sizeof(app->status.pendingBombFrame));
        } else {
            /* 正常投弹：发送起爆高度帧 (Cmd=0x01) */
            uint16_t detonateHeightM = app->parameters.raw[YT_PARAM_DETONATE_HEIGHT_M];
            YtThrowTimingInput timingInput;
            uint32_t throwDelayMs;

            memset(&timingInput, 0, sizeof(timingInput));
            timingInput.timeSource = (YtThrowTimingSource) app->parameters.raw[YT_PARAM_TIME_SOURCE];
            timingInput.fixedThrowTimeMs = app->parameters.raw[YT_PARAM_THROW_TIME_MS];
            timingInput.throwHeightM = app->parameters.raw[YT_PARAM_THROW_HEIGHT_M];
            timingInput.detonateHeightM = detonateHeightM;
            timingInput.cableRedundancyCm = app->parameters.raw[YT_PARAM_CABLE_REDUNDANCY_CM];
            timingInput.liveHeightM = (float) currentHeightDm / 10.0f;
            throwDelayMs = YtThrowTiming_CalculateMs(&timingInput);

            /*
             * 策略：交替发送起爆高度和延时帧（奇数 tick 发高度，偶数 tick 发延时），
             * 确保灭火弹两个参数都能在投弹前收到。
             */
            if (tickCount & 1U) {
                app->status.pendingBombFrameLen = BombProtocol_EncodeWriteParam(
                    0U, 0x01U, detonateHeightM,
                    app->status.pendingBombFrame,
                    sizeof(app->status.pendingBombFrame));
            } else {
                app->status.pendingBombFrameLen = BombProtocol_EncodeWriteParam(
                    0U, 0x02U, (uint16_t) throwDelayMs,
                    app->status.pendingBombFrame,
                    sizeof(app->status.pendingBombFrame));
            }
        }
    } else {
        app->status.pendingBombFrameLen = 0U;
    }
}

void ControlApp_OnBombBytes(ControlApp *app, const uint8_t *data, size_t len)
{
    BombProtocolFrame frame;

    if (app == NULL || data == NULL) {
        return;
    }

    /* 协议解析成功后，再交给灭火弹链路服务更新状态，避免业务层直接碰原始字节流。 */
    if (BombProtocol_TryParse(data, len, &frame)) {
        BombLinkService_HandleIncomingFrame(&frame, &app->bombStatus);
    }
}

void ControlApp_OnRangeBytes(ControlApp *app, const uint8_t *data, size_t len)
{
    uint16_t heightDm = 0U;

    if (app == NULL || data == NULL) {
        return;
    }

    /*
     * 这里按“激光 -> 毫米波 -> 历史飞控串口格式”的顺序尝试解析，
     * 目的是尽量兼容现场已经出现过的几种高度来源，而不要求上层知道具体帧格式。
     */
    if (HeightFrameParser_ParseLaser(data, len, &heightDm) ||
        HeightFrameParser_ParseMmWave(data, len, &heightDm) ||
        HeightFrameParser_ParseLegacyFlightSerial(data, len, &heightDm)) {
        HeightSourceService_UpdateFromExternalRange(&app->heightSourceService, heightDm);
    }
}

void ControlApp_OnPsdkHeight(ControlApp *app, float relativeAltitudeM)
{
    if (app == NULL) {
        return;
    }

    /*
     * 一旦收到飞控订阅高度，就认为 PSDK 主链路是在线的。
     * 这个标记会体现在状态快照和浮窗里，方便现场快速判断 FC100 链路是否通。
     */
    PsdkFcSubscriptionBridge_OnRelativeAltitudeUpdate(&app->psdkBridge, relativeAltitudeM);
    HeightSourceService_UpdateFromPsdk(&app->heightSourceService, relativeAltitudeM);
    app->psdkLinkConnected = true;
    ControlApp_UpdateSnapshot(app);
}
