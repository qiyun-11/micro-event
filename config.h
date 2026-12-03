/**
 * @brief 事件框架全局宏定义，设置管理
 */
#ifndef EVENTS_CONFIG_H
#define EVENTS_CONFIG_H

#define MAX_IDLE_EVENTS 8
#define MAX_EVENTS 16
#define MAX_SUBSCRIBERS 16
#if 0
#define SYS_1MS_WAKEUP
#endif

#if ((MAX_EVENTS & (MAX_EVENTS - 1)) != 0 || MAX_EVENTS==0)
#error "MAX_EVENTS must be a power of 2"
#endif

#endif