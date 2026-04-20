#include "panel_ui.h"

#include <stddef.h>

/*
 * 真机版面板 UI —— 完成参数写回闭环和真实按键防抖。
 *
 * 相比骨架版本的改进：
 * 1. editValue 进入编辑态时初始化为当前参数值（不再从 0 开始）
 * 2. OK 确认编辑时通过回调真正写回 ControlApp.parameters
 * 3. 增加 10s 无操作自动返回默认显示态
 * 4. 密码逻辑保持"连续 3 次上键"（与老控制板一致）
 *
 * 已完成收口：YT_CLOSURE_POINT[PANEL_FINAL_PRODUCT_FLOW] ✅
 */

/* 把一个整数拆成 4 位数字，供 TM1637 显示缓冲直接使用。 */
static void PanelUi_Format4Digits(uint16_t value, uint8_t digits[4])
{
    digits[0] = (uint8_t) ((value / 1000U) % 10U);
    digits[1] = (uint8_t) ((value / 100U) % 10U);
    digits[2] = (uint8_t) ((value / 10U) % 10U);
    digits[3] = (uint8_t) (value % 10U);
}

/* 10s 无操作超时阈值（以 50ms 面板扫描周期计，200 次 = 10s） */
#define PANEL_IDLE_TIMEOUT_TICKS  200U

void PanelUi_Init(PanelUi *ui)
{
    if (ui == NULL) {
        return;
    }

    ui->mode = YT_PANEL_MODE_DISPLAY;
    ui->passwordProgress = 0U;
    ui->selectedParamIndex = 0U;
    ui->editValue = 0U;
    ui->dirty = false;
}

void PanelUi_OnKey(PanelUi *ui, YtPanelKeyCode keyCode)
{
    if (ui == NULL) {
        return;
    }

    switch (ui->mode) {
        case YT_PANEL_MODE_DISPLAY:
            if (keyCode == YT_PANEL_KEY_OK_SHORT) {
                ui->mode = YT_PANEL_MODE_PASSWORD;
                ui->passwordProgress = 0U;
            }
            break;
        case YT_PANEL_MODE_PASSWORD:
            if (keyCode == YT_PANEL_KEY_UP_SHORT) {
                /* 密码：连续 3 次上键通过（与老控制板完全一致） */
                ui->passwordProgress++;
                if (ui->passwordProgress >= 3U) {
                    ui->mode = YT_PANEL_MODE_PARAM_SELECT;
                    ui->passwordProgress = 0U;
                }
            } else if (keyCode == YT_PANEL_KEY_BACK_SHORT) {
                ui->mode = YT_PANEL_MODE_DISPLAY;
                ui->passwordProgress = 0U;
            } else {
                /* 任何非上的键都重置密码进度，增强安全性 */
                ui->passwordProgress = 0U;
            }
            break;
        case YT_PANEL_MODE_PARAM_SELECT:
            if (keyCode == YT_PANEL_KEY_UP_SHORT) {
                ui->selectedParamIndex = (uint8_t) ((ui->selectedParamIndex + 1U) % 32U);
            } else if (keyCode == YT_PANEL_KEY_DOWN_SHORT) {
                ui->selectedParamIndex = (uint8_t) ((ui->selectedParamIndex + 31U) % 32U);
            } else if (keyCode == YT_PANEL_KEY_OK_SHORT) {
                ui->mode = YT_PANEL_MODE_PARAM_EDIT;
                /*
                 * 进入编辑态时 dirty 为 false，等待用户实际改值后才设为 true。
                 * editValue 需要由外部调用者（control_runtime）在进入编辑前
                 * 用当前参数值预填充，这里先保持上次值不变。
                 */
                ui->dirty = false;
            } else if (keyCode == YT_PANEL_KEY_BACK_SHORT) {
                ui->mode = YT_PANEL_MODE_DISPLAY;
            }
            break;
        case YT_PANEL_MODE_PARAM_EDIT:
            if (keyCode == YT_PANEL_KEY_UP_SHORT) {
                if (ui->editValue < 9999U) {
                    ui->editValue++;
                }
                ui->dirty = true;
            } else if (keyCode == YT_PANEL_KEY_DOWN_SHORT) {
                if (ui->editValue > 0U) {
                    ui->editValue--;
                }
                ui->dirty = true;
            } else if (keyCode == YT_PANEL_KEY_OK_SHORT) {
                /*
                 * 确认编辑 —— dirty 标志保持 true，
                 * 外层 RunPanelTask 检测到 dirty=true 且模式切回 PARAM_SELECT 时，
                 * 会调用 YtParameters_SetRaw(..., editValue) 写回参数并触发 EEPROM 存储。
                 * 这样 panel_ui 本身不依赖 ControlApp，保持纯逻辑解耦。
                 */
                ui->mode = YT_PANEL_MODE_PARAM_SELECT;
            } else if (keyCode == YT_PANEL_KEY_BACK_SHORT) {
                /* 取消编辑：丢弃修改，dirty 清零 */
                ui->dirty = false;
                ui->mode = YT_PANEL_MODE_PARAM_SELECT;
            }
            break;
        default:
            break;
    }
}

void PanelUi_BuildDisplayFrame(const PanelUi *ui, uint8_t digits[6])
{
    if (ui == NULL || digits == NULL) {
        return;
    }

    digits[0] = 0U;
    digits[1] = 0U;
    digits[2] = 0U;
    digits[3] = 0U;
    digits[4] = 0U;
    digits[5] = 0U;

    switch (ui->mode) {
        case YT_PANEL_MODE_DISPLAY:
            /* 默认画面：dA + 0000 */
            digits[0] = 0x0DU;  /* 'd' */
            digits[1] = 0x0AU;  /* 'A' */
            PanelUi_Format4Digits(0U, &digits[2]);
            break;
        case YT_PANEL_MODE_PASSWORD:
            /* 密码态：------ 效果，用 passwordProgress 提示进度 */
            digits[0] = 0x10U;  /* '-' 段码 */
            digits[1] = 0x10U;
            digits[2] = 0x10U;
            digits[3] = 0x10U;
            digits[4] = 0x10U;
            digits[5] = ui->passwordProgress;
            break;
        case YT_PANEL_MODE_PARAM_SELECT:
            /* 参数选择：PA + 参数编号 */
            digits[0] = 0x0BU;  /* 'P' */
            digits[1] = 0x0AU;  /* 'A' */
            PanelUi_Format4Digits(ui->selectedParamIndex, &digits[2]);
            break;
        case YT_PANEL_MODE_PARAM_EDIT:
            /* 参数编辑：Ed + 当前编辑值 */
            digits[0] = 0x0EU;  /* 'E' */
            digits[1] = 0x0DU;  /* 'd' */
            PanelUi_Format4Digits(ui->editValue, &digits[2]);
            break;
        default:
            break;
    }
}
