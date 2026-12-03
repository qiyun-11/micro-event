#ifndef FRAMEWORK_SUBSCRIBER_H
#define FRAMEWORK_SUBSCRIBER_H
#include "event.h"

typedef void (*Subscriber_Handler_fn)(const event_t *evt, void *context);
typedef struct subscriber{
    eventType_t subscribe_evt;
    Subscriber_Handler_fn handler;
    void* priv;           /* 注册时传入的上下文 */
    void* last_payload;   /* 最近一次匹配事件的载荷指针 */
}subscriber_t;

void subseriber_pool_init(void);
subscriber_t subscriber_make(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context);
event_t Subscriber_add(subscriber_t* subscriber);

#endif