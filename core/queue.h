/**
 * @brief 两个队列实现，管理。包括全局事件队列和IDLE队列，剩下的订阅者队列在subscriber中单独实现
 */
#ifndef FRAMEWORK_QUEUE_H
#define FRAMEWORK_QUEUE_H

#include "config.h"
#include "event.h"
#include <stdint.h>

typedef void (*IDLE_fn)(void);

#ifdef USE_CONST_IDLE_POOL
extern PLATFORM_CONST_IDLE IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS];
#endif

void Queue_init(void);
event_t Queue_push(event_t evt);
event_t Queue_pushfront(event_t evt);
event_t Queue_pop(void);
uint8_t Queue_is_empty(void);

#ifndef USE_CONST_IDLE_POOL
event_t Queue_idle_add(IDLE_fn fn);
uint8_t Queue_idle_del(IDLE_fn fn);
#endif
IDLE_fn Queue_idle_get(void);


#endif
