#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "bsp_tm1637.h"
#include "control_app.h"
#include "panel_keycodes.h"
#include "panel_ui.h"
#include "psdk_platform.h"
#include "widget_bridge.h"

#define YT_RUNTIME_FLOATING_WINDOW_LEN 128U

/**
 * @brief 控制板运行时总上下文。
 *
 * 这个结构可以理解成“新控制板的软件总装配件”：
 * - 上面接本地面板和 DJI Widget 输入
 * - 中间接统一控制核心 `ControlApp`
 * - 下面接显示刷新、PSDK 平台状态、参数落盘
 *
 * 老项目里这类胶水逻辑往往散落在 `main.c`、定时扫描和串口回调附近，
 * 不利于交接和后续扩展。现在统一收口到 `ControlRuntime` 后，
 * `Core/` 只负责调度，不再直接承载业务判断。
 */
typedef struct {
    /* 真正的业务内核，所有投放、安全、参数和状态汇总都在这里。 */
    ControlApp controlApp;
    /* 本地 TM1637 面板菜单状态机，保留老控制板的本地交互习惯。 */
    PanelUi panelUi;
    /* PSDK 平台适配层状态，后续接 DJI Core 时继续沿用。 */
    PsdkPlatformState psdkPlatform;
    /* 提供给 Delivery App 浮窗的文本缓存。 */
    char floatingWindow[YT_RUNTIME_FLOATING_WINDOW_LEN];
    /* TM1637 刷新缓冲区，先生成显示内容再统一下发到驱动。 */
    uint8_t displayDigits[YT_TM1637_DIGIT_COUNT];
    /* 上一次读到的按键掩码，用于做简单边沿判定，避免重复触发。 */
    uint8_t lastPanelKeyMask;
    /* 运行时初始化完成标记，便于后续扩展启动自检。 */
    bool isInitialized;
} ControlRuntime;

/* 完成运行时各子模块初始化，并尝试从 EEPROM 恢复兼容参数。 */
void ControlRuntime_Init(ControlRuntime *runtime);
/* 把 DJI Widget 输入翻译成内部控制事件，再交给控制核心排队处理。 */
void ControlRuntime_SubmitWidgetInput(ControlRuntime *runtime, E_DjiWidgetType type, uint32_t index, int32_t value);
/* 把本地面板按键提交给面板状态机。 */
void ControlRuntime_SubmitPanelKey(ControlRuntime *runtime, YtPanelKeyCode keyCode);
/* 灭火弹串口收到字节流后，从这里进入业务层。 */
void ControlRuntime_OnBombBytes(ControlRuntime *runtime, const uint8_t *data, size_t len);
/* 外部测距或高度串口收到字节流后，从这里进入业务层。 */
void ControlRuntime_OnRangeBytes(ControlRuntime *runtime, const uint8_t *data, size_t len);
/* 飞控订阅到相对高度后，从这里更新控制核心。 */
void ControlRuntime_OnPsdkHeight(ControlRuntime *runtime, float relativeAltitudeM);
/* 周期性刷新 PSDK 侧供电状态和浮窗内容。 */
void ControlRuntime_RunPsdkTask(ControlRuntime *runtime);
/* 10 ms 控制心跳：事件处理、安全判定、状态机推进都在这里。 */
void ControlRuntime_RunControlTask(ControlRuntime *runtime, uint32_t elapsedTicks10ms);
/* 扫描本地面板并刷新 TM1637 显示。 */
void ControlRuntime_RunPanelTask(ControlRuntime *runtime);
/* 预留通信任务入口，保持和最终 FreeRTOS 任务边界一致。 */
void ControlRuntime_RunCommTask(ControlRuntime *runtime);
/* 把脏参数按项写回 EEPROM，避免一次写太多阻塞主循环。 */
void ControlRuntime_RunStorageTask(ControlRuntime *runtime);
