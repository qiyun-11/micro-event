#include "dispatcher.h"
#include <stdint.h>
#include <stddef.h>
void dispatcher(event_t* evt){
#ifndef USE_CONST_SUB_POOL
    Subscriber_dispatch_begin();
#endif
    uint8_t count = Subscriber_get_count();
    for(uint8_t i=0;i<count ;++i){
        PLATFORM_CONST_SUB subscriber_t *sub = Subscriber_get_from_start(i);
        if(sub != NULL && evt->event_type == sub->subscribe_evt){
            if(sub->handler != NULL) {
                sub->handler(evt, sub->priv);
            }
        }
    }
#ifndef USE_CONST_SUB_POOL
    Subscriber_dispatch_end();
#endif
    return;
}
