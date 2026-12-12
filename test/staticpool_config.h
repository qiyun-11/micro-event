#ifndef EVENTS_CONFIG_H
#define EVENTS_CONFIG_H

#define USE_CONST_SUB_POOL
#define USE_CONST_IDLE_POOL

/* Three entries exercise Idle wrap at a non-power-of-two capacity. */
#define MAX_SUBSCRIBERS 3
#define MAX_IDLE_EVENTS 3
#define MAX_EVENTS 4

#endif
