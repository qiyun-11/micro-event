#ifndef FRAMEWORK_PORT_H
#define FRAMEWORK_PORT_H
#include "stm32f10x.h"
static inline uint32_t  Port_enter_critical(void){
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static inline void Port_exit_critical(uint32_t saved){
    __set_PRIMASK(saved);
}
static inline void Port_Sleep(void){
    __WFI();
}

#ifdef SYS_1MS_WAKEUP
uint32_t Port_1ms_wakeup_enable(void);
uint64_t Get_systick_ms(void);
#endif

#endif