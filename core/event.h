/**
 * @brief event事件定义，publish发布函数（发布不等于注册，还没有入队）
 */

#ifndef FRAMEWORK_EVENT_H
#define FRAMEWORK_EVENT_H
#include <stdbool.h>

typedef enum events{
    EVT_OK,
    EVENT_ERR,
    RINGBUF_READ_ERR,
    RINGBUF_WRITE_ERR,
    RINGBUF_FULL,
    RINGBUF_EMPTY,
    IDLE_QUEUE_FULL,
    NULL_PTR_ERR,
    SUBSCRIBER_POOL_FULL,
    NORMAL_EVT_0,
    NORMAL_EVT_1
}eventType_t;

typedef struct event{
    void* priv;
    eventType_t event_type;
}event_t;

static inline event_t event_make(eventType_t tyoe,void* priv){
    event_t evt;
    evt.event_type = tyoe;
    evt.priv = priv;
    return evt;
}
#endif

