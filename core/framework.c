#include "framework.h"
#include "config.h"
#ifdef SYS_1MS_WAKEUP
#include "porting.h"
#endif
void Framework_init(void){
    subseriber_pool_init();
    Queue_init();
}
void Framework_loop(void){
    #ifdef SYS_1MS_WAKEUP
    Port_1ms_wakeup_config();
    #endif
    while(1){
        event_t evt = Queue_pop();
        if(evt.event_type != RINGBUF_EMPTY){
            dispatcher(evt);
        }else{
            IDLE_fn cb = Queue_idle_get();
            if(cb!=NULL) cb();
        }
    }
}