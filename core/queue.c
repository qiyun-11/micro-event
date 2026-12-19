#include "queue_ringbuf.h"
#include "queue.h"
#include "porting.h"
#include "config.h"
#include <stddef.h>

#ifndef USE_CONST_IDLE_POOL
static uint8_t IDLE_queue_idx=0;
static IDLE_fn IDLE_queue[MAX_IDLE_EVENTS];
#endif

static uint8_t IDLE_queue_read_idx=0;
static ring_buffer_t evt_buf;

void Queue_init(void){
    Queue_ringbuf_init(&evt_buf);
    IDLE_queue_read_idx=0;
#ifndef USE_CONST_IDLE_POOL
    IDLE_queue_idx=0;
    for (size_t i = 0; i < MAX_IDLE_EVENTS; ++i) {
        IDLE_queue[i] = NULL;
    }
#endif
}

uint8_t Queue_is_empty(void){
    return evt_buf.count == 0;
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

IDLE_fn Queue_idle_get(void){
    IDLE_fn cb;
    uint32_t saved = Port_enter_critical();
#ifndef USE_CONST_IDLE_POOL
    if (IDLE_queue_idx == 0) {
        Port_exit_critical(saved);
        return NULL;
    }
    cb = IDLE_queue[IDLE_queue_read_idx++];
    IDLE_queue_read_idx %= IDLE_queue_idx;
#endif
#ifdef USE_CONST_IDLE_POOL
    cb = IDLE_queue_const[IDLE_queue_read_idx++];
    IDLE_queue_read_idx %= MAX_IDLE_EVENTS;
#endif
    Port_exit_critical(saved);
    return cb;
}

#ifndef USE_CONST_IDLE_POOL
event_t Queue_idle_add(IDLE_fn fn){
    event_t err = {0};
    if(fn == NULL){
        err.event_type = NULL_PTR_ERR;
        return err;
    }
    uint32_t saved = Port_enter_critical();
    if(IDLE_queue_idx>=MAX_IDLE_EVENTS){
        Port_exit_critical(saved);
        event_t full = {
            .event_type = IDLE_QUEUE_FULL,
            .priv = NULL
        };
        return full;
    }
    IDLE_queue[IDLE_queue_idx] = fn;
    IDLE_queue_idx += 1;
    Port_exit_critical(saved);
    return err;
}

uint8_t Queue_idle_del(IDLE_fn fn){
    uint8_t write = 0;
    uint8_t removed = 0;
    uint32_t saved = Port_enter_critical();
    uint8_t next = IDLE_queue_read_idx;

    for(uint8_t read = 0;read < IDLE_queue_idx;read++){
        if(IDLE_queue[read] == fn){
            removed++;
            if (read < IDLE_queue_read_idx){
                --next;
            }
            continue;
        }
        if(write != read){
            IDLE_queue[write] = IDLE_queue[read];
        }

        write++;
    }

    IDLE_queue_idx = write;
    IDLE_queue_read_idx = next < write ? next : 0;
    Port_exit_critical(saved);
    return removed;
}
#endif
event_t Queue_pushfront(event_t evt){
    if (evt.event_type == RINGBUF_EMPTY){
        return event_make(EVENT_ERR, NULL);
    }
    uint32_t saved = Port_enter_critical();
    event_t res = ringbuf_pushfront(&evt_buf,evt);
    Port_exit_critical(saved);
    return res;
}
