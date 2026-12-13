#ifndef FRAMEWORK_PORT_H
#define FRAMEWORK_PORT_H
#include <stdint.h>
#include <avr/interrupt.h>
#include <avr/io.h>
static inline uint8_t  Port_enter_critical(void){
    uint8_t saved_sreg = SREG;
    cli();
    return saved_sreg;
}

static inline void Port_exit_critical(uint8_t saved){
    __asm__ __volatile__ ("" ::: "memory");
    SREG = saved;
    __asm__ __volatile__ ("" ::: "memory", "cc");
}
static inline void Port_Sleep(void){

}

#ifdef SYS_1MS_WAKEUP
void Port_1ms_wakeup_config(void){
    void(0);
}
#endif

#endif
