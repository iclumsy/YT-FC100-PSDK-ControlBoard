#include "main.h"

/*
 * 真机版调度时基 —— 使用 TIM1 产生 10ms 精确中断节拍。
 *
 * TIM1 是 APB2 定时器（84 MHz 时钟源），通过预分频和自动重载产生精确 10ms 中断。
 * 对比之前的 SysTick 轮询阻塞方案，TIM1 中断方式的优势：
 * 1. 不阻塞主循环，idle 期间 CPU 可以低功耗等待
 * 2. 定时精度不受其他代码执行时间影响
 * 3. 与 HAL_Delay / SysTick 不冲突（SysTick 留给 HAL 库自己用）
 *
 * 已完成收口：YT_CLOSURE_POINT[FINAL_TIMEBASE] ✅
 */

static volatile uint32_t s_schedulerTickFlag = 0U;

static TIM_HandleTypeDef htim1;

void MX_TIM1_Init(void)
{
    /*
     * TIM1 挂在 APB2 上，时钟源 = 84 MHz（APB2 84 MHz × 2 / 2 = 84 MHz）
     *
     * 目标：10ms 中断周期
     * 计算：84,000,000 / (Prescaler+1) / (Period+1) = 100 Hz
     *       Prescaler = 8399  → 84 MHz / 8400 = 10 KHz
     *       Period    = 99    → 10 KHz / 100 = 100 Hz = 10ms
     */
    __HAL_RCC_TIM1_CLK_ENABLE();

    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 8399U;
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 99U;
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0U;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

    HAL_TIM_Base_Init(&htim1);

    /* 开启 TIM1 更新中断 */
    HAL_NVIC_SetPriority(TIM1_UP_TIM10_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(TIM1_UP_TIM10_IRQn);

    /* 启动定时器 */
    HAL_TIM_Base_Start_IT(&htim1);
}

void MX_TIM1_WaitSchedulerTick(void)
{
    /*
     * 主循环中等待 TIM1 中断置位标志。
     * 使用 WFI 指令在空闲期间降低功耗，中断到来时自动唤醒。
     */
    while (s_schedulerTickFlag == 0U) {
        __WFI();
    }
    s_schedulerTickFlag = 0U;
}

/*
 * TIM1 更新中断服务程序。
 * STM32 的中断向量表中 TIM1_UP 和 TIM10 共享同一个中断线。
 */
void TIM1_UP_TIM10_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim1);
}

/*
 * HAL 库定时器回调 —— 在中断上下文中设置调度标志。
 * 主循环的 WFI 会在此中断后被唤醒，进入下一个调度周期。
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1) {
        s_schedulerTickFlag = 1U;
    }
}
