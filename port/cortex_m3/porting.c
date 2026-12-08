#include "config.h"
#include "porting.h"

#ifdef SYS_1MS_WAKEUP

uint32_t Port_1ms_wakeup_enable(void){
    return SysTick_Config(SystemCoreClock / 1000U);
}
void Port_1ms_wakeup_config(void){
    SystemCoreClockUpdate();

    if (Port_1ms_wakeup_enable() != 0U) {
        /* 配置失败，进入板级错误处理。 */
        for (;;) {}
    }
}

#endif
