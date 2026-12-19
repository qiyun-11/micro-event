#include "framework.h"
#include "config.h"
#include <stddef.h>
#include "dispatcher.h"
#include "queue.h"
#include "subscriber.h"
#include "porting.h"
void Framework_init(void){

#ifndef USE_CONST_SUB_POOL
    subseriber_pool_init();
#endif
    Queue_init();
    #ifdef SYS_1MS_WAKEUP
    Port_1ms_wakeup_config();
    #endif
}
void Framework_loop(void){
    while(1){
        Framework_Step();
    }
}
void Framework_Step(void){
    event_t evt = Queue_pop();
    if(evt.event_type != RINGBUF_EMPTY){
            dispatcher(&evt);
    }else{
        IDLE_fn cb = Queue_idle_get();
        if(cb!=NULL) cb();
    }
}
void Framework_sleep(void){
    uint32_t saved = Port_enter_critical();
    if (Queue_is_empty()) {
        Port_Sleep();
    }
    Port_exit_critical(saved);
}
event_t Event_publish(eventType_t type,void* priv){
    event_t evt = event_make(type,priv);
    return(Queue_push(evt));
}
#ifndef USE_CONST_SUB_POOL
event_t Subscriber_publish(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context,uint8_t id)
{
    subscriber_t sub = subscriber_make(subscribe_evt,handler,context,id);
    return Subscriber_add(&sub);
}
uint8_t Subscriber_logout(uint8_t id){
    return Subscriber_del(id);
}
#endif

#ifndef USE_CONST_IDLE_POOL
event_t Framework_idle_add(IDLE_fn fn){
    return Queue_idle_add(fn);
}

uint8_t Framework_idle_del(IDLE_fn fn){
    return Queue_idle_del(fn);
}
#endif

event_t Event_pushfront(eventType_t type,void* priv){
    event_t evt = event_make(type,priv);
    return(Queue_pushfront(evt));
}
