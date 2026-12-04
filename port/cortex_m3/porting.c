#include "config.h"
#include "porting.h"

#ifdef SYS_1MS_WAKEUP

static volatile uint64_t systick_counter_ms;

uint32_t Port_1ms_wakeup_enable(void)
{
    return SysTick_Config(SystemCoreClock / 1000U);
}

void SysTick_Handler(void)
{
    ++systick_counter_ms;
}

void Port_1ms_wakeup_config(void){
    SystemCoreClockUpdate();

    if (Port_1ms_wakeup_enable() != 0U) {
        /* 配置失败，进入板级错误处理。 */
        for (;;) {}
    }
}

uint64_t Get_systick_ms(void)
{
    uint32_t saved = Port_enter_critical();
    uint64_t value = systick_counter_ms;
    Port_exit_critical(saved);
    return value;
}

#endif