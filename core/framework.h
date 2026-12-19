#ifndef FRAMEWORK_H
#define FRAMEWORK_H

#include "config.h"
#include "event.h"
#include "subscriber.h"
#include "queue.h"

void Framework_init(void);
void Framework_loop(void);
void Framework_Step(void);
void Framework_sleep(void);
event_t Event_publish(eventType_t type,void* priv);
event_t Event_pushfront(eventType_t type,void* priv);

#ifndef USE_CONST_SUB_POOL
event_t Subscriber_publish(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context,uint8_t id);
uint8_t Subscriber_logout(uint8_t id);
#endif

#ifndef USE_CONST_IDLE_POOL
event_t Framework_idle_add(IDLE_fn fn);
uint8_t Framework_idle_del(IDLE_fn fn);
#endif

#endif
