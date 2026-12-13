#include <stdio.h>
#include <stdlib.h>

#include "framework.h"

#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #condition); \
            exit(EXIT_FAILURE);                                                   \
        }                                                                         \
    } while (0)

typedef struct {
    eventType_t type;
    const void *payload;
    const void *context;
} delivery_t;

static delivery_t deliveries[3];
static unsigned int delivery_count;
static unsigned int idle_count;
static int context_a, context_b, context_c;
static int tail_payload, front_payload;
static unsigned int wakeup_config_calls;

void Port_1ms_wakeup_config(void)
{
    ++wakeup_config_calls;
}

static void record_delivery(const event_t *event, void *context)
{
    CHECK(delivery_count < sizeof(deliveries) / sizeof(deliveries[0]));
    deliveries[delivery_count++] = (delivery_t){event->event_type, event->priv, context};
}

static void idle_a(void) { CHECK(idle_count++ % MAX_IDLE_EVENTS == 0); }
static void idle_b(void) { CHECK(idle_count++ % MAX_IDLE_EVENTS == 1); }
static void idle_c(void) { CHECK(idle_count++ % MAX_IDLE_EVENTS == 2); }

PLATFORM_CONST_SUB subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS] = {
    {.subscribe_evt = NORMAL_EVT_0, .handler = record_delivery, .priv = &context_a},
    {.subscribe_evt = NORMAL_EVT_1, .handler = record_delivery, .priv = &context_b},
    {.subscribe_evt = NORMAL_EVT_0, .handler = record_delivery, .priv = &context_c},
};

PLATFORM_CONST_IDLE IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS] = {idle_a, idle_b, idle_c};

static void check_delivery(unsigned int index, eventType_t type, const void *payload,
                           const void *context)
{
    CHECK(deliveries[index].type == type);
    CHECK(deliveries[index].payload == payload);
    CHECK(deliveries[index].context == context);
}

int main(void)
{
    Framework_init();
    CHECK(wakeup_config_calls == 1);

    CHECK(Event_publish(NORMAL_EVT_0, &tail_payload).event_type == EVT_OK);
    CHECK(Event_pushfront(NORMAL_EVT_1, &front_payload).event_type == EVT_OK);

    Framework_Step();
    CHECK(delivery_count == 1 && idle_count == 0);
    check_delivery(0, NORMAL_EVT_1, &front_payload, &context_b);

    Framework_Step();
    CHECK(delivery_count == 3 && idle_count == 0);
    check_delivery(1, NORMAL_EVT_0, &tail_payload, &context_a);
    check_delivery(2, NORMAL_EVT_0, &tail_payload, &context_c);
    puts("PASS static dispatch and pushfront");

    for (unsigned int i = 0; i < 2U * MAX_IDLE_EVENTS + 1U; ++i) {
        Framework_Step();
        CHECK(idle_count == i + 1U && delivery_count == 3);
    }
    CHECK(wakeup_config_calls == 1);
    puts("PASS static idle wrap");
    return EXIT_SUCCESS;
}
