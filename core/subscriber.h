#ifndef FRAMEWORK_SUBSCRIBER_H
#define FRAMEWORK_SUBSCRIBER_H

#include "config.h"
#include "event.h"
#include <stdint.h>

typedef void (*Subscriber_Handler_fn)(const event_t *evt, void *context);
typedef struct subscriber{
    eventType_t subscribe_evt;
    uint8_t id;
    Subscriber_Handler_fn handler;
    void* priv;           /* 注册时传入的上下文 */
}subscriber_t;

#ifdef USE_CONST_SUB_POOL
extern PLATFORM_CONST_SUB subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS];
#endif

subscriber_t subscriber_make(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context,uint8_t id);
#ifndef USE_CONST_SUB_POOL
void subseriber_pool_init(void);
event_t Subscriber_add(subscriber_t* subscriber);   
uint8_t Subscriber_del(uint8_t id);
void Subscriber_dispatch_begin(void);
void Subscriber_dispatch_end(void);
#endif     
uint8_t Subscriber_get_count(void);
PLATFORM_CONST_SUB subscriber_t *Subscriber_get_from_start(uint8_t index);

#endif
