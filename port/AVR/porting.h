#ifndef FRAMEWORK_PORT_H
#define FRAMEWORK_PORT_H
#include <stdint.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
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
    sleep_enable();
    sleep_cpu();
    sleep_disable();
}

#ifdef SYS_1MS_WAKEUP
#error "SYS_1MS_WAKEUP is not supported on AVR; configure a timer in the application"
#endif

#endif
