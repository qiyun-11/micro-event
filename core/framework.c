#include "framework.h"
#include "config.h"
#include <stddef.h>
#include "dispatcher.h"
#include "queue.h"
#ifdef SYS_1MS_WAKEUP
#include "porting.h"
#endif
void Framework_init(void){
    #ifdef SYS_1MS_WAKEUP
    Port_1ms_wakeup_config();
    #endif
    subseriber_pool_init();
    Queue_init();
}
void Framework_loop(void){
    while(1){
        Framework_Step();
    }
}
void Framework_Step(void){
    event_t evt = Queue_pop();
    if(evt.event_type != RINGBUF_EMPTY){
            dispatcher(evt);
    }else{
        IDLE_fn cb = Queue_idle_get();
        if(cb!=NULL) cb();
    }
}
event_t Event_publish(eventType_t type,void* priv){
    event_t evt = event_make(type,priv);
    return(Queue_push(evt));
}
event_t Subscriber_publish(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context)
{
    subscriber_t sub = subscriber_make(subscribe_evt,handler,context);
    return Subscriber_add(&sub);
}
