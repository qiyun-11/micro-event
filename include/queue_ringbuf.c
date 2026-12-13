#include "queue_ringbuf.h"
#include <string.h>
#include "config.h"
void Queue_ringbuf_init(ring_buffer_t* me){
    if(me == NULL){
        return;
    }
    me->head = 0;
    me->tail = 0;
    me->count = 0;
    memset(me->buffer, 0, sizeof(me->buffer));
}

event_t ringbuf_write_evt(ring_buffer_t* me,event_t evt){
    event_t err_evt = {0};//EVT_OK枚举是0
    if(me == NULL) {
        err_evt.event_type = RINGBUF_WRITE_ERR;
        err_evt.priv = NULL;
        return err_evt;
    }
    if(me->count >= MAX_EVENTS) {
        err_evt.event_type = RINGBUF_FULL;
        err_evt.priv = NULL;
        return err_evt;
    }
    me->buffer[me->tail] = evt;
    me->tail = (me->tail + 1) & (MAX_EVENTS - 1);
    me->count++;
    return err_evt;
}
event_t ringbuf_read_evt(ring_buffer_t* me){
    if(me == NULL){
        event_t err_evt;
        err_evt.event_type = RINGBUF_READ_ERR;
        err_evt.priv = NULL;
        return err_evt;
    }
    if(me->count == 0){
        event_t err_evt;
        err_evt.event_type = RINGBUF_EMPTY;
        err_evt.priv = NULL;
        return err_evt;
    }
    event_t res;
    res = me->buffer[me->head];
    me->head = (me->head + 1) & (MAX_EVENTS - 1);
    me->count--;
    return res;
}

event_t ringbuf_pushfront(ring_buffer_t* me,event_t evt){
    event_t err = {0};
    if(me == NULL){
        err.event_type = NULL_PTR_ERR;
        return err;
    }
    if(me->count >= MAX_EVENTS){
        err.event_type = RINGBUF_FULL;
        return err;
    }
    //me->head = (me->head == 0) ? (uint16_t)(MAX_EVENTS - 1) : (uint16_t)(me->head - 1);
    me->head = ((me->head - 1u) & (MAX_EVENTS - 1u));
    me->buffer[me->head] = evt;
    me->count++;
    return err;
}
