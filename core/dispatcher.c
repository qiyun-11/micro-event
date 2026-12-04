#include "dispatcher.h"
#include "config.h"
#include <stdint.h>
#include <stddef.h>
extern subscriber_t subscriber_pool[MAX_SUBSCRIBERS];
extern uint8_t subscriber_pool_idx;
event_t dispatcher(event_t evt){
    event_t err = {0};
    for(uint8_t i=0;i<subscriber_pool_idx ;i++){
        subscriber_t *sub = &subscriber_pool[i];
        if(evt.event_type == sub->subscribe_evt){
            sub->last_payload = evt.priv;
            if(sub->handler != NULL) {
                sub->handler(&evt, sub->priv);
            }
        }
    }
    return err;
}
