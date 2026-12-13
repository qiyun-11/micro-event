#include "subscriber.h"
#include "config.h"
#include <stddef.h>
#include <stdint.h>

#ifndef USE_CONST_SUB_POOL
static uint8_t subscriber_pool_idx=0;
static subscriber_t subscriber_pool[MAX_SUBSCRIBERS];

void subseriber_pool_init(void){
    subscriber_t initial = {
        .handler = NULL,
        .priv = NULL,
        .subscribe_evt = (eventType_t)NULL
    };
    for(uint8_t i=0;i<MAX_SUBSCRIBERS;i++) subscriber_pool[i]=initial;
    subscriber_pool_idx=0;
}
#endif

subscriber_t subscriber_make(eventType_t subscribe_evt,
                            Subscriber_Handler_fn handler,
                            void* context,uint8_t id)
{
    subscriber_t sub = {
        .handler = handler,
        .priv = context,
        .subscribe_evt = subscribe_evt,
        .id = id
    };
    return sub;
}

#ifndef USE_CONST_SUB_POOL
/**
 * @brief 如成功，返回的event.priv是subscriber的句柄指针
 */
event_t Subscriber_add(subscriber_t* subscriber){
    event_t err = {0};
    if(subscriber == NULL){
        err.event_type = NULL_PTR_ERR;
        err.priv = NULL;
        return err;
    }
    if(subscriber_pool_idx>=MAX_SUBSCRIBERS) {
        err.event_type = SUBSCRIBER_POOL_FULL;
        err.priv = NULL;
        return err;
    }
    subscriber_t *slot = &subscriber_pool[subscriber_pool_idx++];
    *slot = *subscriber;
    err.priv = slot;
    return err;
}

/**
 *  @brief sub删除，返回已删除个数
 */
uint8_t Subscriber_del(uint8_t id){
    uint8_t write = 0;
    uint8_t removed = 0;

    for(uint8_t read = 0;read < subscriber_pool_idx;read++){
        if(subscriber_pool[read].id == id){
            removed++;
            continue;
        }
        if(write != read){
            subscriber_pool[write] = subscriber_pool[read];
        }

        write++;
    }
    // 清理尾部失效元素
    #ifdef DEBUG
    for(uint8_t i = write; i < subscriber_pool_idx; i++){
        subscriber_pool[i].handler = NULL;
        subscriber_pool[i].priv = NULL;
    }
    #endif
    subscriber_pool_idx = write;
    return removed;
}
#endif

uint8_t Subscriber_get_count(void){
#ifndef USE_CONST_SUB_POOL
    return subscriber_pool_idx;
#endif

#ifdef USE_CONST_SUB_POOL
    return MAX_SUBSCRIBERS;
#endif
}
PLATFORM_CONST_SUB subscriber_t *Subscriber_get_from_start(uint8_t index){
    //if(index >= subscriber_pool_idx){
    //    return NULL;
    //}
#ifndef USE_CONST_SUB_POOL
    return &subscriber_pool[index];
#endif

#ifdef USE_CONST_SUB_POOL
    return &subscriber_pool_const[index];
#endif
}
