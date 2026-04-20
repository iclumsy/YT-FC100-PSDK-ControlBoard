#include "control_runtime.h"

#include <stddef.h>
#include <string.h>

#include "bsp_at24c02.h"
#include "bsp_pca9685.h"
#include "main.h"
#include "param_store_service.h"
#include "psdk_power_service.h"
#include "servo_scheduler.h"
#include "yt_param_ids.h"

/* ---------- UART DMA 环形接收缓冲 ---------- */
#define YT_BOMB_RX_BUF_SIZE   64U
#define YT_RANGE_RX_BUF_SIZE  64U

static uint8_t  s_bombRxBuf[YT_BOMB_RX_BUF_SIZE];
static uint16_t s_bombRxOldPos;
static uint8_t  s_rangeRxBuf[YT_RANGE_RX_BUF_SIZE];
static uint16_t s_rangeRxOldPos;
static bool     s_commDmaStarted;

#define YT_PANEL_KEYMASK_OK     0x01U
#define YT_PANEL_KEYMASK_UP     0x02U
#define YT_PANEL_KEYMASK_DOWN   0x04U
#define YT_PANEL_KEYMASK_BACK   0x08U

/*
 * 新板第一次上电时，EEPROM 往往还是擦除态，全 0 或全 0xFF 都很常见。
 * 这里先把这种情况识别出来，避免把“空白存储器”误当成一组有效参数覆盖默认值。
 */
static bool ControlRuntime_IsBlankImage(const uint8_t *image, size_t imageLen)
{
    bool allZero = true;
    bool allFF = true;
    size_t index;

    if (image == NULL) {
        return true;
    }

    for (index = 0U; index < imageLen; ++index) {
        if (image[index] != 0x00U) {
            allZero = false;
        }
        if (image[index] != 0xFFU) {
            allFF = false;
        }
    }

    return allZero || allFF;
}

static void ControlRuntime_LoadParametersFromStorage(ControlRuntime *runtime)
{
    uint8_t image[YT_AT24C02_IMAGE_SIZE_BYTES];

    if (runtime == NULL) {
        return;
    }

    if (!BspAt24c02_Read(0U, image, sizeof(image))) {
        return;
    }

    /*
     * 首次装机、刚更换 EEPROM、或者还没做现场调参时，这里很可能读到空白镜像。
     * 这种情况下直接保留 `ControlApp_Init()` 已经装载好的兼容默认参数，
     * 这样最符合老控制板“新板上电即可按默认值运行”的习惯。
     */
    if (ControlRuntime_IsBlankImage(image, sizeof(image))) {
        return;
    }

    if (ParamStoreService_Load(&runtime->controlApp.parameters, image)) {
        ControlApp_SyncConfiguration(&runtime->controlApp);
    }
}

static void ControlRuntime_RefreshFloatingWindow(ControlRuntime *runtime)
{
    if (runtime == NULL) {
        return;
    }

    /* 浮窗始终使用统一状态快照生成，避免本地显示和遥控端出现口径不一致。 */
    WidgetBridge_FormatFloatingWindow(&runtime->controlApp.status.snapshot,
                                      runtime->floatingWindow,
                                      sizeof(runtime->floatingWindow));
}

static void ControlRuntime_RefreshDisplay(ControlRuntime *runtime)
{
    if (runtime == NULL) {
        return;
    }

    /* 面板显示先在内存里拼好，再一次性交给驱动，后续更换显示硬件也更好改。 */
    PanelUi_BuildDisplayFrame(&runtime->panelUi, runtime->displayDigits);
    BspTm1637_WriteDigits(runtime->displayDigits);
}

static YtPanelKeyCode ControlRuntime_DecodePanelKey(uint8_t keyMask)
{
    /*
     * 当前版本先保留老面板常用的短按语义。
     * 如果后续客户需要长按、组合键或更多按键类型，可以优先从这里扩展映射。
     */
    if ((keyMask & YT_PANEL_KEYMASK_OK) != 0U) {
        return YT_PANEL_KEY_OK_SHORT;
    }
    if ((keyMask & YT_PANEL_KEYMASK_UP) != 0U) {
        return YT_PANEL_KEY_UP_SHORT;
    }
    if ((keyMask & YT_PANEL_KEYMASK_DOWN) != 0U) {
        return YT_PANEL_KEY_DOWN_SHORT;
    }
    if ((keyMask & YT_PANEL_KEYMASK_BACK) != 0U) {
        return YT_PANEL_KEY_BACK_SHORT;
    }

    return YT_PANEL_KEY_NONE;
}

static void ControlRuntime_FlushOneDirtyParameter(ControlRuntime *runtime)
{
    YtParamId id;

    if (runtime == NULL || !runtime->controlApp.parameters.dirty) {
        return;
    }

    /*
     * EEPROM 写入速度慢，而且 I2C 连续写太久会拖慢控制循环。
     * 这里故意每次只刷一个脏参数，换取运行时更平稳的节奏。
     */
    for (id = 0; id < YT_PARAM_COUNT; ++id) {
        if (!YtParameters_IsItemDirty(&runtime->controlApp.parameters, id)) {
            continue;
        }

        if (ParamStoreService_SaveDirtyItem(&runtime->controlApp.parameters, id)) {
            YtParameters_ClearDirty(&runtime->controlApp.parameters, id);
        }
        break;
    }
}

void ControlRuntime_Init(ControlRuntime *runtime)
{
    if (runtime == NULL) {
        return;
    }

    /*
     * 初始化顺序按“先业务默认值，再外设与平台状态，最后恢复存储参数”的思路组织：
     * 1. 先保证应用层有一套能跑的默认配置
     * 2. 再拉起面板和 PSDK 平台环境
     * 3. 最后尝试用 EEPROM 覆盖默认值
     *
     * 这样即使现场 EEPROM 异常，控制板也不会因为没参数就直接失效。
     */
    memset(runtime, 0, sizeof(*runtime));
    ControlApp_Init(&runtime->controlApp);
    PanelUi_Init(&runtime->panelUi);
    PsdkPlatform_Init(&runtime->psdkPlatform);
    PsdkPowerService_RequestHighPower(true);
    PsdkPowerService_UpdateMountState();

    /* 初始化 PCA9685（50 Hz），并把所有舵机归到关闭角 */
    BspPca9685_Init();
    {
        ServoOutputFrame initFrame;
        uint8_t ch;
        ServoScheduler_BuildFrame(&runtime->controlApp.doorStateMachine, &initFrame);
        for (ch = 0; ch < YT_PCA9685_CHANNEL_COUNT; ch++) {
            BspPca9685_WriteChannel(ch, initFrame.channelPwm[ch]);
        }
    }

    ControlRuntime_LoadParametersFromStorage(runtime);
    ControlRuntime_RefreshDisplay(runtime);
    ControlRuntime_RefreshFloatingWindow(runtime);

    /* 启动 DMA 环形接收：灭火弹 + 测距 */
    s_bombRxOldPos  = 0;
    s_rangeRxOldPos = 0;
    s_commDmaStarted = true;
    HAL_UART_Receive_DMA(&huart1, s_bombRxBuf, YT_BOMB_RX_BUF_SIZE);
    HAL_UART_Receive_DMA(&huart4, s_rangeRxBuf, YT_RANGE_RX_BUF_SIZE);

    runtime->isInitialized = true;
}

void ControlRuntime_SubmitWidgetInput(ControlRuntime *runtime, E_DjiWidgetType type, uint32_t index, int32_t value)
{
    YtControlEvent event;

    if (runtime == NULL) {
        return;
    }

    /* Widget 入口只负责“翻译”和“排队”，不在这里直接动舱门，便于统一安全管控。 */
    if (WidgetBridge_MapInput(type, index, value, &event)) {
        ControlApp_SubmitEvent(&runtime->controlApp, event);
    }
}

void ControlRuntime_SubmitPanelKey(ControlRuntime *runtime, YtPanelKeyCode keyCode)
{
    if (runtime == NULL) {
        return;
    }

    PanelUi_OnKey(&runtime->panelUi, keyCode);
    ControlRuntime_RefreshDisplay(runtime);
}

void ControlRuntime_OnBombBytes(ControlRuntime *runtime, const uint8_t *data, size_t len)
{
    if (runtime == NULL) {
        return;
    }

    ControlApp_OnBombBytes(&runtime->controlApp, data, len);
}

void ControlRuntime_OnRangeBytes(ControlRuntime *runtime, const uint8_t *data, size_t len)
{
    if (runtime == NULL) {
        return;
    }

    ControlApp_OnRangeBytes(&runtime->controlApp, data, len);
}

void ControlRuntime_OnPsdkHeight(ControlRuntime *runtime, float relativeAltitudeM)
{
    if (runtime == NULL) {
        return;
    }

    /* 飞控高度一旦更新，浮窗里的高度和计算结果也要立即跟着刷新。 */
    ControlApp_OnPsdkHeight(&runtime->controlApp, relativeAltitudeM);
    ControlRuntime_RefreshFloatingWindow(runtime);
}

void ControlRuntime_RunPsdkTask(ControlRuntime *runtime)
{
    if (runtime == NULL) {
        return;
    }

    /*
     * 当前阶段这里主要维护两件事：
     * 1. 请求高功率挂载状态
     * 2. 维持浮窗文本刷新
     *
     * 等后续把 DJI Core 真正接进来后，这里仍然会是 PSDK 周期任务的落点。
     */
    PsdkPowerService_RequestHighPower(true);
    PsdkPowerService_UpdateMountState();
    ControlRuntime_RefreshFloatingWindow(runtime);
}

void ControlRuntime_RunControlTask(ControlRuntime *runtime, uint32_t elapsedTicks10ms)
{
    ServoOutputFrame frame;
    uint8_t ch;

    if (runtime == NULL) {
        return;
    }

    /* 10 ms 心跳：推进安全 + 状态机 */
    ControlApp_Tick10ms(&runtime->controlApp, elapsedTicks10ms);

    /* 把状态机的开/关结果转成 16 路 PWM 并写到 PCA9685 */
    ServoScheduler_BuildFrame(&runtime->controlApp.doorStateMachine, &frame);
    for (ch = 0; ch < YT_PCA9685_CHANNEL_COUNT; ch++) {
        BspPca9685_WriteChannel(ch, frame.channelPwm[ch]);
    }

    /* LED 心跳翻转 */
    HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_13);

    ControlRuntime_RefreshFloatingWindow(runtime);
}

void ControlRuntime_RunPanelTask(ControlRuntime *runtime)
{
    YtPanelKeyCode keyCode;
    uint8_t keyMask;

    if (runtime == NULL) {
        return;
    }

    keyMask = BspTm1637_ReadKeys();
    if (keyMask != runtime->lastPanelKeyMask) {
        /* 用“按键状态变化”触发一次事件，避免按住按键时每个周期都重复进入菜单。 */
        keyCode = ControlRuntime_DecodePanelKey(keyMask);
        if (keyCode != YT_PANEL_KEY_NONE) {
            PanelUi_OnKey(&runtime->panelUi, keyCode);
        }
        runtime->lastPanelKeyMask = keyMask;
    }

    /* 面板参数写回闭环：编辑确认后 → ControlApp.parameters */
    if (runtime->panelUi.dirty &&
        runtime->panelUi.mode == YT_PANEL_MODE_PARAM_SELECT) {
        YtParameters_SetRaw(&runtime->controlApp.parameters,
                            (YtParamId)runtime->panelUi.selectedParamIndex,
                            runtime->panelUi.editValue);
        ControlApp_SyncConfiguration(&runtime->controlApp);
        runtime->panelUi.dirty = false;
    }

    ControlRuntime_RefreshDisplay(runtime);
}

void ControlRuntime_RunCommTask(ControlRuntime *runtime)
{
    uint16_t newPos, len;

    if (runtime == NULL || !s_commDmaStarted) {
        return;
    }

    /* --- 1. USART1 DMA 环形缓冲 → 灭火弹回包 --- */
    newPos = (uint16_t)(YT_BOMB_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx));
    if (newPos != s_bombRxOldPos) {
        if (newPos > s_bombRxOldPos) {
            ControlRuntime_OnBombBytes(runtime, &s_bombRxBuf[s_bombRxOldPos],
                                       newPos - s_bombRxOldPos);
        } else {
            /* 环形越界：先尾部再头部 */
            ControlRuntime_OnBombBytes(runtime, &s_bombRxBuf[s_bombRxOldPos],
                                       YT_BOMB_RX_BUF_SIZE - s_bombRxOldPos);
            if (newPos > 0) {
                ControlRuntime_OnBombBytes(runtime, s_bombRxBuf, newPos);
            }
        }
        s_bombRxOldPos = newPos;
    }

    /* --- 2. UART4 DMA 环形缓冲 → 测距/高度数据 --- */
    newPos = (uint16_t)(YT_RANGE_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(huart4.hdmarx));
    if (newPos != s_rangeRxOldPos) {
        if (newPos > s_rangeRxOldPos) {
            ControlRuntime_OnRangeBytes(runtime, &s_rangeRxBuf[s_rangeRxOldPos],
                                        newPos - s_rangeRxOldPos);
        } else {
            ControlRuntime_OnRangeBytes(runtime, &s_rangeRxBuf[s_rangeRxOldPos],
                                        YT_RANGE_RX_BUF_SIZE - s_rangeRxOldPos);
            if (newPos > 0) {
                ControlRuntime_OnRangeBytes(runtime, s_rangeRxBuf, newPos);
            }
        }
        s_rangeRxOldPos = newPos;
    }

    /* --- 3. 待发灭火弹帧 → 半双工发送 --- */
    len = runtime->controlApp.status.pendingBombFrameLen;
    if (len > 0) {
        HAL_HalfDuplex_EnableTransmitter(&huart1);
        HAL_UART_Transmit(&huart1,
                          runtime->controlApp.status.pendingBombFrame,
                          len, 50);
        HAL_HalfDuplex_EnableReceiver(&huart1);
        runtime->controlApp.status.pendingBombFrameLen = 0;
    }
}

void ControlRuntime_RunStorageTask(ControlRuntime *runtime)
{
    if (runtime == NULL) {
        return;
    }

    /* 存储任务只做一件事：趁着低频周期，把修改过的参数慢慢刷回 EEPROM。 */
    ControlRuntime_FlushOneDirtyParameter(runtime);
}
