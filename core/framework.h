#ifndef FRAMEWORK_H
#define FRAMEWORK_H

#include "event.h"
#include "subscriber.h"
#include "dispatcher.h"
#include "queue.h"
#include "queue_ringbuf.h"
#include <stddef.h>

void Framework_init(void);
void Framework_loop(void);
void Framework_Step(void);
static inline event_t Event_publish(eventType_t type,void* priv){
    event_t evt = event_make(type,priv);
    return(Queue_push(evt));
}
static inline event_t Subscriber_publish(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context)
{
    subscriber_t sub = subscriber_make(subscribe_evt,handler,context);
    return Subscriber_add(&sub);
}


#endif