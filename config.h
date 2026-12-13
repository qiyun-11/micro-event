/**
 * @brief 事件框架全局宏定义，设置管理
 */
#ifndef EVENTS_CONFIG_H
#define EVENTS_CONFIG_H

#define MAX_IDLE_EVENTS 8
#define MAX_EVENTS 8
#define MAX_SUBSCRIBERS 8

#if 0
#define USE_CONST_SUB_POOL
#endif

#if 0
#define USE_CONST_IDLE_POOL
#endif

#ifndef PLATFORM_CONST
#if defined(__AVR__) && defined(__FLASH)
#define PLATFORM_CONST const __flash
#else
#define PLATFORM_CONST const
#endif
#endif

#ifdef USE_CONST_SUB_POOL
#define PLATFORM_CONST_SUB PLATFORM_CONST
#else
#define PLATFORM_CONST_SUB const
#endif

#ifdef USE_CONST_IDLE_POOL
#define PLATFORM_CONST_IDLE PLATFORM_CONST
#else
#define PLATFORM_CONST_IDLE const
#endif

#if 0
#define DEBUG
#endif

#if 0
#define SYS_1MS_WAKEUP
#endif

#if ((MAX_EVENTS & (MAX_EVENTS - 1)) != 0 || MAX_EVENTS==0 || MAX_EVENTS >255)
#error "MAX_EVENTS must be a power of 2,and between 1 and 255"
#endif

#if (MAX_IDLE_EVENTS > 255 || MAX_IDLE_EVENTS < 1)
#error "MAX_IDLE_EVENTS must between 1 and 255"
#endif
#if (MAX_SUBSCRIBERS > 255 || MAX_SUBSCRIBERS < 1)
#error "MAX_SUBSCRIBERS must between 1 and 255"
#endif
#endif
