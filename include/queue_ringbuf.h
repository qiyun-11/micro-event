/**
 * @brief 事件全局队列，环形缓冲区实现
 */
#ifndef QUEUE_RINGBUF_H
#define QUEUE_RINGBUF_H
#include "event.h"
#include "config.h"
#include <stdint.h>
typedef struct{
    event_t buffer[MAX_EVENTS];     // 数据存储区
    uint8_t head;       // 读指针（头部）
    uint8_t tail;       // 写指针（尾部）
    uint8_t count;      // 事件个数
    //uint8_t size;       // 缓冲区总大小
} ring_buffer_t;

void Queue_ringbuf_init(ring_buffer_t* me);
event_t ringbuf_write_evt(ring_buffer_t* me, event_t evt);//-1表示失败，0表示成功
event_t ringbuf_read_evt(ring_buffer_t* me);
event_t ringbuf_pushfront(ring_buffer_t* me,event_t evt);
#endif
