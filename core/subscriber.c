#include "subscriber.h"
#include "config.h"
#include "porting.h"
#include <stddef.h>
#include <stdint.h>

#ifndef USE_CONST_SUB_POOL
/* subscribe_evt is set to this value when an entry is removed during dispatch. */
#define SUBSCRIBER_REMOVED ((eventType_t)-1)

static uint8_t subscriber_pool_idx=0;
static subscriber_t subscriber_pool[MAX_SUBSCRIBERS];
static uint8_t subscriber_dispatch_depth=0;

void subseriber_pool_init(void){
    subscriber_t initial = {
        .handler = NULL,
        .priv = NULL,
        .subscribe_evt = (eventType_t)NULL
    };
    for(uint8_t i=0;i<MAX_SUBSCRIBERS;i++) subscriber_pool[i]=initial;
    subscriber_pool_idx=0;
    subscriber_dispatch_depth=0;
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
    uint32_t saved = Port_enter_critical();
    if(subscriber_pool_idx>=MAX_SUBSCRIBERS) {
        Port_exit_critical(saved);
        err.event_type = SUBSCRIBER_POOL_FULL;
        err.priv = NULL;
        return err;
    }
    subscriber_t *slot = &subscriber_pool[subscriber_pool_idx++];
    *slot = *subscriber;
    err.priv = slot;
    Port_exit_critical(saved);
    return err;
}

/**
 *  @brief sub删除，返回已删除个数
 */
uint8_t Subscriber_del(uint8_t id){
    uint8_t write = 0;
    uint8_t removed = 0;
    uint32_t saved = Port_enter_critical();

    /* A callback may remove subscriptions while the dispatcher is using the table. */
    if(subscriber_dispatch_depth != 0){
        for(uint8_t read = 0;read < subscriber_pool_idx;read++){
            if(subscriber_pool[read].subscribe_evt != SUBSCRIBER_REMOVED &&
               subscriber_pool[read].id == id){
                subscriber_pool[read].handler = NULL;
                subscriber_pool[read].priv = NULL;
                subscriber_pool[read].subscribe_evt = SUBSCRIBER_REMOVED;
                removed++;
            }
        }
        Port_exit_critical(saved);
        return removed;
    }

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
    Port_exit_critical(saved);
    return removed;
}

void Subscriber_dispatch_begin(void){
    uint32_t saved = Port_enter_critical();
    subscriber_dispatch_depth++;
    Port_exit_critical(saved);
}

void Subscriber_dispatch_end(void){
    uint32_t saved = Port_enter_critical();
    if(subscriber_dispatch_depth != 0){
        subscriber_dispatch_depth--;
    }
    if(subscriber_dispatch_depth == 0){
        uint8_t write = 0;
        for(uint8_t read = 0;read < subscriber_pool_idx;read++){
            if(subscriber_pool[read].subscribe_evt == SUBSCRIBER_REMOVED){
                continue;
            }
            if(write != read){
                subscriber_pool[write] = subscriber_pool[read];
            }
            write++;
        }
        #ifdef DEBUG
        for(uint8_t i = write; i < subscriber_pool_idx; i++){
            subscriber_pool[i].handler = NULL;
            subscriber_pool[i].priv = NULL;
        }
        #endif
        subscriber_pool_idx = write;
    }
    Port_exit_critical(saved);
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
#ifndef USE_CONST_SUB_POOL
    if(index >= subscriber_pool_idx){
        return NULL;
    }
    return &subscriber_pool[index];
#endif

#ifdef USE_CONST_SUB_POOL
    if(index >= MAX_SUBSCRIBERS){
        return NULL;
    }
    return &subscriber_pool_const[index];
#endif
}
