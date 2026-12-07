#include "queue_ringbuf.h"
#include "queue.h"
#include "porting.h"
#include "config.h"
#include "string.h"
static uint8_t IDLE_queue_idx=0;
static uint8_t IDLE_queue_read_idx=0;
static IDLE_fn IDLE_queue[MAX_IDLE_EVENTS];
static ring_buffer_t evt_buf;

void Queue_init(void){
    ringbuf_init(&evt_buf);
    IDLE_queue_idx=0;
    IDLE_queue_read_idx=0;
    for (size_t i = 0; i < MAX_IDLE_EVENTS; ++i) {
        IDLE_queue[i] = NULL;
    }
}

event_t Queue_push(event_t evt){
    if (evt.event_type == RINGBUF_EMPTY) {
        return event_make(EVENT_ERR, NULL);
    }
    uint32_t saved = Port_enter_critical();
    event_t res = ringbuf_write_evt(&evt_buf,evt);
    Port_exit_critical(saved);
    return res;
}
event_t Queue_pop(void){
    uint32_t saved = Port_enter_critical();
    event_t res = ringbuf_read_evt(&evt_buf);
    Port_exit_critical(saved);
    return res;
}


event_t Queue_idle_add(IDLE_fn fn){
    event_t err = {0};
    if(IDLE_queue_idx>=MAX_IDLE_EVENTS){
        event_t err = {
            .event_type = IDLE_QUEUE_FULL,
            .priv = NULL
        };
        return err;
    }
    IDLE_queue[IDLE_queue_idx] = fn;
    IDLE_queue_idx += 1;
    return err;
}

IDLE_fn Queue_idle_get(void){
    if (IDLE_queue_idx == 0) {
        return NULL;
    }
    IDLE_fn cb = IDLE_queue[IDLE_queue_read_idx++];
    IDLE_queue_read_idx %= IDLE_queue_idx;
    return cb;
}
