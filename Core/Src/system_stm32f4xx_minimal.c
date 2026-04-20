#include "main.h"

#define YT_SCB_CPACR_ADDR     ((volatile uint32_t *) 0xE000ED88UL)
#define YT_SCB_CP10_CP11_FULL ((3UL << 20) | (3UL << 22))

/*
 * 这是一个“先够用、再逐步收口”的最小系统文件。
 * 它的职责只有两件事：
 * 1. 让导入的 STM32 启动汇编可以安全进入 C 代码
 * 2. 提前打开 FPU，匹配当前硬浮点编译选项
 *
 * 更完整的 RCC / HAL 时钟初始化会在正式 STM32F407 HAL 工程并入后接管。
 */
uint32_t SystemCoreClock = 16000000U;

void SystemInit(void)
{
    /* 使能 CP10 / CP11 全权限访问，允许后续浮点运算正常执行。 */
    *YT_SCB_CPACR_ADDR |= YT_SCB_CP10_CP11_FULL;
}

void SystemCoreClockUpdate(void)
{
    /* 当前最小系统文件不维护动态时钟树，这里先保留空实现。 */
}
