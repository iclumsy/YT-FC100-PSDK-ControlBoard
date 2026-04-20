#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "panel_keycodes.h"

typedef enum {
    YT_PANEL_MODE_DISPLAY = 0,
    YT_PANEL_MODE_PASSWORD,
    YT_PANEL_MODE_PARAM_SELECT,
    YT_PANEL_MODE_PARAM_EDIT
} YtPanelMode;

/**
 * @brief 本地面板状态机。
 *
 * 这个模块保留老控制板“显示 -> 密码 -> 选参数 -> 改参数”的操作习惯，
 * 但把流程拆成了清晰状态，便于后续解释和维护。
 */
typedef struct {
    YtPanelMode mode;
    uint8_t passwordProgress;
    uint8_t selectedParamIndex;
    uint16_t editValue;
    bool dirty;
} PanelUi;

/* 初始化面板状态。 */
void PanelUi_Init(PanelUi *ui);
/* 处理一枚按键事件。 */
void PanelUi_OnKey(PanelUi *ui, YtPanelKeyCode keyCode);
/* 根据当前状态拼出一帧待显示的 TM1637 数据。 */
void PanelUi_BuildDisplayFrame(const PanelUi *ui, uint8_t digits[6]);
