#ifndef FRAMEWORK_H
#define FRAMEWORK_H

#include "event.h"
#include "subscriber.h"

void Framework_init(void);
void Framework_loop(void);
void Framework_Step(void);
event_t Event_publish(eventType_t type,void* priv);
event_t Subscriber_publish(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context,uint8_t id);
uint8_t Subscriber_logout(uint8_t id);
#endif
