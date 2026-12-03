#include "subscriber.h"
#include "config.h"
#include <stddef.h>
#include <stdint.h>
#include "string.h"
uint8_t subscriber_pool_idx=0;
subscriber_t subscriber_pool[MAX_SUBSCRIBERS];

void subseriber_pool_init(void){
    memset(subscriber_pool,0xFF,sizeof(subscriber_pool));
}

subscriber_t subscriber_make(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context)
{
    subscriber_t sub = {
        .handler = handler,
        .priv = context,
        .subscribe_evt = subscribe_evt
    };
    return sub;
}
/**
 * @brief 如成功，返回的event.priv是subscriber的句柄指针
 */
event_t Subscriber_add(subscriber_t* subscriber){
    event_t err = {0};
    if(subscriber == NULL){
        err.event_type = NULL_PTR_ERR;
        err.priv = NULL;
        return err;
    }
    if(subscriber_pool_idx>=MAX_SUBSCRIBERS) {
        err.event_type = SUBSCRIBER_POOL_FULL;
        err.priv = NULL;
        return err;
    }
    subscriber_t *slot = &subscriber_pool[subscriber_pool_idx++];
    *slot = *subscriber;
    slot->last_payload = NULL;
    err.priv = slot;
    return err;
}
