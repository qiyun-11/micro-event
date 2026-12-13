#define MICRO_EVENT_IMPLEMENTATION
#include "micro_event_avr.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <stddef.h>

static void toggle_pb0(const event_t *event, void *context)
{
    (void)event;
    (void)context;
    PORTB ^= _BV(PB0);
}

static void toggle_pb1(const event_t *event, void *context)
{
    (void)event;
    (void)context;
    PORTB ^= _BV(PB1);
}

static void idle_set(void)
{
    PORTB |= _BV(PB2);
}

static void idle_clear(void)
{
    PORTB &= (uint8_t)~_BV(PB2);
}

PLATFORM_CONST_SUB subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS] = {
    {.subscribe_evt = NORMAL_EVT_0, .handler = toggle_pb0},
    {.subscribe_evt = NORMAL_EVT_0, .handler = toggle_pb1},
    {.subscribe_evt = NORMAL_EVT_1, .handler = toggle_pb1},
    {.subscribe_evt = NORMAL_EVT_1, .handler = toggle_pb0},
};

PLATFORM_CONST_IDLE IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS] = {idle_set, idle_clear};

ISR(TIM0_COMPA_vect)
{
    uint8_t pins = PINB;
    eventType_t type = (pins & _BV(PB3)) ? NORMAL_EVT_1 : NORMAL_EVT_0;
    event_t result;
    if (pins & _BV(PB4)) {
        result = Event_pushfront(type, NULL);
    } else {
        result = Event_publish(type, NULL);
    }

    if (result.event_type != EVT_OK) {
        PORTB |= _BV(PB2);
    }
}

int main(void)
{
    cli();
    DDRB |= _BV(PB0) | _BV(PB1) | _BV(PB2);
    PORTB = _BV(PB3) | _BV(PB4);
    Framework_init();

    TCCR0B = 0;
    TCCR0A = _BV(WGM01);
    TCNT0 = 0;
    OCR0A = 149;
    TIFR0 = _BV(OCF0A);
    TIMSK0 = _BV(OCIE0A);
    TCCR0B = _BV(CS01) | _BV(CS00);

    sei();
    Framework_loop();
}
