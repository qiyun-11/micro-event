#include "dispatcher.h"
#include <stdint.h>
#include <stddef.h>
event_t dispatcher(event_t evt){
    uint8_t count = Subscriber_get_count();
    event_t err = {0};
    for(uint8_t i=0;i<count ;++i){
        const subscriber_t *sub = Subscriber_get_from_start(i);
        if(evt.event_type == sub->subscribe_evt){
            if(sub->handler != NULL) {
                sub->handler(&evt, sub->priv);
            }
        }
    }
    return err;
}
