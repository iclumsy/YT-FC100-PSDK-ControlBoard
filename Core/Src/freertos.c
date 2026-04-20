#include "main.h"

#include <stddef.h>

#include "control_runtime.h"

/* 当前先用函数指针描述逻辑任务入口，后续切正式线程时能保持任务职责不变。 */
typedef void (*YtRuntimeTaskEntry)(ControlRuntime *runtime);

typedef struct {
    const char *name;
    uint16_t periodTicks10ms;
    uint16_t elapsedTicks10ms;
    YtRuntimeTaskEntry entry;
} YtRuntimeTaskSlot;

static ControlRuntime s_ytControlRuntime;

static void Freertos_RunPsdkTask(ControlRuntime *runtime)
{
    ControlRuntime_RunPsdkTask(runtime);
}

static void Freertos_RunControlTask(ControlRuntime *runtime)
{
    ControlRuntime_RunControlTask(runtime, 1U);
}

static void Freertos_RunPanelTask(ControlRuntime *runtime)
{
    ControlRuntime_RunPanelTask(runtime);
}

static void Freertos_RunCommTask(ControlRuntime *runtime)
{
    ControlRuntime_RunCommTask(runtime);
}

static void Freertos_RunStorageTask(ControlRuntime *runtime)
{
    ControlRuntime_RunStorageTask(runtime);
}

/*
 * 这里先把最终希望保留的任务边界固定下来：
 * - `psdk_task`：DJI 平台状态与浮窗
 * - `control_task`：控制核心 10 ms 心跳
 * - `panel_task`：本地面板扫描与显示
 * - `comm_task`：外部串口通信入口
 * - `storage_task`：参数落盘
 *
 * 即使当前还不是正式 FreeRTOS 线程，这张表也能帮助后续交接时快速看懂“谁负责什么”。
 */
static YtRuntimeTaskSlot s_ytRuntimeTaskSlots[] = {
    { "psdk_task", 10U, 0U, Freertos_RunPsdkTask },
    { "control_task", 1U, 0U, Freertos_RunControlTask },
    { "panel_task", 2U, 0U, Freertos_RunPanelTask },
    { "comm_task", 1U, 0U, Freertos_RunCommTask },
    { "storage_task", 50U, 0U, Freertos_RunStorageTask }
};

void MX_FREERTOS_Init(void)
{
    /*
     * 最终 FC100 版本会把这些逻辑任务映射成正式的 CMSIS-RTOS / FreeRTOS 线程。
     * 当前先用合作式任务表把任务责任钉死，这样：
     * - 宿主测试和目标构建都能先跑通
     * - 代码结构已经接近最终形态
     * - 以后补正式线程对象时，不需要重新拆业务模块
     */
    size_t index;

    ControlRuntime_Init(&s_ytControlRuntime);

    for (index = 0U; index < (sizeof(s_ytRuntimeTaskSlots) / sizeof(s_ytRuntimeTaskSlots[0])); ++index) {
        s_ytRuntimeTaskSlots[index].elapsedTicks10ms = 0U;
    }
}

void MX_FREERTOS_RunSchedulerStep(void)
{
    size_t index;

    for (index = 0U; index < (sizeof(s_ytRuntimeTaskSlots) / sizeof(s_ytRuntimeTaskSlots[0])); ++index) {
        YtRuntimeTaskSlot *task = &s_ytRuntimeTaskSlots[index];

        /* 每经过一个 10 ms 节拍就给任务累计一次，达到周期后执行并清零。 */
        task->elapsedTicks10ms++;
        if (task->elapsedTicks10ms < task->periodTicks10ms) {
            continue;
        }

        task->elapsedTicks10ms = 0U;
        task->entry(&s_ytControlRuntime);
    }
}
