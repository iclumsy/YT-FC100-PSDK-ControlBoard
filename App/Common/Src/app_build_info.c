#include "app_build_info.h"

/**
 * Keep these symbols as simple constant strings so they can be reused in
 * startup logs, diagnostics pages, and host-side smoke tests without any
 * platform dependency.
 */
const char YT_BUILD_INFO_PROJECT_NAME[] = "YT-FC100-PSDK-ControlBoard";
const char YT_BUILD_INFO_TARGET_MCU[] = "STM32F407RGT6";
