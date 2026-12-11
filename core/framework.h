#ifndef FRAMEWORK_H
#define FRAMEWORK_H

#include "event.h"
#include "subscriber.h"
#include "queue.h"

void Framework_init(void);
void Framework_loop(void);
void Framework_Step(void);
event_t Event_publish(eventType_t type,void* priv);
event_t Event_pushfront(eventType_t type,void* priv);
event_t Subscriber_publish(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context,uint8_t id);
uint8_t Subscriber_logout(uint8_t id);

event_t Framework_idle_add(IDLE_fn fn);
uint8_t Framework_idle_del(IDLE_fn fn);
#endif
