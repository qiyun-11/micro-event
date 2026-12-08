#ifndef FRAMEWORK_SUBSCRIBER_H
#define FRAMEWORK_SUBSCRIBER_H
#include "event.h"
#include <stdint.h>

typedef void (*Subscriber_Handler_fn)(const event_t *evt, void *context);
typedef struct subscriber{
    eventType_t subscribe_evt;
    uint8_t id;
    Subscriber_Handler_fn handler;
    void* priv;           /* 注册时传入的上下文 */
}subscriber_t;

void subseriber_pool_init(void);
subscriber_t subscriber_make(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context,uint8_t id);
event_t Subscriber_add(subscriber_t* subscriber);        
uint8_t Subscriber_get_count(void);
const subscriber_t *Subscriber_get_from_start(uint8_t index);
uint8_t Subscriber_del(uint8_t id);

#endif
