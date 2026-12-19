#include <stdint.h>
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <process.h>
#else
#include <errno.h>
#include <spawn.h>
#include <sys/wait.h>
extern char **environ;
#endif

#include "config.h"
#include "framework.h"
#include "queue.h"

#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #condition); \
            exit(EXIT_FAILURE);                                                   \
        }                                                                         \
    } while (0)

enum { test_skipped = 77 };

static unsigned int idle_calls;
#ifdef SYS_1MS_WAKEUP
static unsigned int wakeup_config_calls;

void Port_1ms_wakeup_config(void)
{
    ++wakeup_config_calls;
}
#endif

static void count_idle(void)
{
    ++idle_calls;
}

static void count_event(const event_t *evt, void *context)
{
    unsigned int *calls = context;

    CHECK(evt->event_type == NORMAL_EVT_0);
    ++*calls;
}

typedef struct {
    const int *samples;
    size_t received;
} fifo_log_t;

static void record_fifo_event(const event_t *evt, void *context)
{
    fifo_log_t *log = context;

    CHECK(evt->event_type == NORMAL_EVT_0);
    CHECK(log->received <= MAX_EVENTS);
    CHECK(evt->priv == &log->samples[log->received]);
    CHECK(*(const int *)evt->priv == (int)log->received);
    ++log->received;
}

static int test_queue_full(void)
{
    int samples[MAX_EVENTS + 1];
    fifo_log_t log = { .samples = samples };

    CHECK(Subscriber_publish(NORMAL_EVT_0, record_fifo_event, &log, 1).event_type == EVT_OK);
    CHECK(Framework_idle_add(count_idle).event_type == EVT_OK);
    for (size_t i = 0; i < MAX_EVENTS; ++i) {
        samples[i] = (int)i;
        CHECK(Event_publish(NORMAL_EVT_0, &samples[i]).event_type == EVT_OK);
    }
    samples[MAX_EVENTS] = MAX_EVENTS;
    CHECK(Event_publish(NORMAL_EVT_0, &samples[MAX_EVENTS]).event_type == RINGBUF_FULL);

    Framework_Step();
    CHECK(log.received == 1);
    CHECK(Event_publish(NORMAL_EVT_0, &samples[MAX_EVENTS]).event_type == EVT_OK);

    for (size_t i = 1; i <= MAX_EVENTS; ++i) {
        Framework_Step();
        CHECK(log.received == i + 1);
        CHECK(idle_calls == 0);
    }
    Framework_Step();
    CHECK(idle_calls == 1);
    return EXIT_SUCCESS;
}

static int test_queue_empty(void)
{
    unsigned int calls = 0;

    CHECK(Subscriber_publish(NORMAL_EVT_0, count_event, &calls, 1).event_type == EVT_OK);
    CHECK(Queue_pop().event_type == RINGBUF_EMPTY);
    Framework_Step();
    CHECK(calls == 0);

    CHECK(Event_publish(RINGBUF_EMPTY, NULL).event_type == EVENT_ERR);
    CHECK(Queue_pop().event_type == RINGBUF_EMPTY);
    return EXIT_SUCCESS;
}

static int test_no_subscribers(void)
{
    unsigned int calls = 0;

    CHECK(Subscriber_publish(NORMAL_EVT_0, count_event, &calls, 1).event_type == EVT_OK);
    CHECK(Framework_idle_add(count_idle).event_type == EVT_OK);
    CHECK(Event_publish(NORMAL_EVT_1, NULL).event_type == EVT_OK);
    Framework_Step();
    CHECK(calls == 0);
    CHECK(idle_calls == 0);

    CHECK(Event_publish(NORMAL_EVT_0, NULL).event_type == EVT_OK);
    Framework_Step();
    CHECK(calls == 1);
    Framework_Step();
    CHECK(idle_calls == 1);
    return EXIT_SUCCESS;
}

typedef struct {
    const int *sample;
    unsigned int *next;
    unsigned int position;
    unsigned int calls;
} subscriber_log_t;

static void record_subscriber(const event_t *evt, void *context)
{
    subscriber_log_t *log = context;

    CHECK(evt->event_type == NORMAL_EVT_0);
    CHECK(evt->priv == log->sample);
    CHECK(*log->next == log->position);
    ++*log->next;
    ++log->calls;
}

static int test_multiple_subscribers(void)
{
    if (MAX_SUBSCRIBERS < 2) {
        puts("Requires at least two subscription slots.");
        return test_skipped;
    }

    int sample = 42;
    unsigned int next = 0;
    subscriber_log_t first = { .sample = &sample, .next = &next, .position = 0 };
    subscriber_log_t second = { .sample = &sample, .next = &next, .position = 1 };

    CHECK(Subscriber_publish(NORMAL_EVT_0, record_subscriber, &first, 1).event_type == EVT_OK);
    if (MAX_SUBSCRIBERS > 2) {
        CHECK(Subscriber_publish(NORMAL_EVT_0, NULL, NULL, 1).event_type == EVT_OK);
    }
    CHECK(Subscriber_publish(NORMAL_EVT_0, record_subscriber, &second, 1).event_type == EVT_OK);

    CHECK(Event_publish(NORMAL_EVT_0, &sample).event_type == EVT_OK);
    Framework_Step();
    CHECK(first.calls == 1 && second.calls == 1);
    CHECK(next == 2);
    return EXIT_SUCCESS;
}

static int test_subscriber_pool_full(void)
{
    unsigned int calls = 0;

    for (size_t i = 0; i < MAX_SUBSCRIBERS; ++i) {
        CHECK(Subscriber_publish(NORMAL_EVT_0, count_event, &calls, 1).event_type == EVT_OK);
    }
    CHECK(Subscriber_publish(NORMAL_EVT_0, count_event, &calls, 1).event_type
          == SUBSCRIBER_POOL_FULL);
    CHECK(Event_publish(NORMAL_EVT_0, NULL).event_type == EVT_OK);
    Framework_Step();
    CHECK(calls == MAX_SUBSCRIBERS);

    CHECK(Subscriber_logout(1) == MAX_SUBSCRIBERS);
    CHECK(Subscriber_publish(NORMAL_EVT_0, count_event, &calls, 1).event_type == EVT_OK);
    CHECK(Event_publish(NORMAL_EVT_0, NULL).event_type == EVT_OK);
    Framework_Step();
    CHECK(calls == MAX_SUBSCRIBERS + 1U);
    return EXIT_SUCCESS;
}

static int test_subscriber_logout(void)
{
    if (MAX_SUBSCRIBERS < 4) {
        puts("Requires at least four subscription slots.");
        return test_skipped;
    }

    enum { removed_group = 1, kept_group = 2, added_group = 3 };
    int sample = 42;
    unsigned int next = 0;
    unsigned int removed_calls = 0;
    subscriber_log_t first = { .sample = &sample, .next = &next, .position = 0 };
    subscriber_log_t second = { .sample = &sample, .next = &next, .position = 1 };
    subscriber_log_t added = { .sample = &sample, .next = &next, .position = 2 };

    CHECK(Subscriber_publish(NORMAL_EVT_0, count_event, &removed_calls, removed_group).event_type == EVT_OK);
    CHECK(Subscriber_publish(NORMAL_EVT_0, record_subscriber, &first, kept_group).event_type == EVT_OK);
    CHECK(Subscriber_publish(NORMAL_EVT_1, count_event, &removed_calls, removed_group).event_type == EVT_OK);
    CHECK(Subscriber_publish(NORMAL_EVT_0, record_subscriber, &second, kept_group).event_type == EVT_OK);

    CHECK(Subscriber_logout(removed_group) == 2);
    CHECK(Subscriber_logout(removed_group) == 0);
    CHECK(Subscriber_publish(NORMAL_EVT_0, record_subscriber, &added, added_group).event_type == EVT_OK);

    CHECK(Event_publish(NORMAL_EVT_1, NULL).event_type == EVT_OK);
    Framework_Step();
    CHECK(removed_calls == 0 && next == 0);

    CHECK(Event_publish(NORMAL_EVT_0, &sample).event_type == EVT_OK);
    Framework_Step();
    CHECK(removed_calls == 0 && next == 3);
    CHECK(first.calls == 1 && second.calls == 1 && added.calls == 1);
    return EXIT_SUCCESS;
}

typedef struct {
    int initial;
    int queued;
    int follow_up;
    const int *received[3];
    size_t count;
} republish_log_t;

static void republish_event(const event_t *evt, void *context)
{
    republish_log_t *log = context;

    CHECK(evt->event_type == NORMAL_EVT_0);
    CHECK(log->count < sizeof(log->received) / sizeof(log->received[0]));
    log->received[log->count++] = evt->priv;
    if (evt->priv == &log->initial) {
        CHECK(Event_publish(NORMAL_EVT_0, &log->follow_up).event_type == EVT_OK);
    }
}

static int test_republish(void)
{
    republish_log_t log = { .initial = 1, .queued = 2, .follow_up = 3 };

    CHECK(Subscriber_publish(NORMAL_EVT_0, republish_event, &log, 1).event_type == EVT_OK);
    CHECK(Event_publish(NORMAL_EVT_0, &log.initial).event_type == EVT_OK);
    if (MAX_EVENTS > 1) {
        CHECK(Event_publish(NORMAL_EVT_0, &log.queued).event_type == EVT_OK);
    }

    Framework_Step();
    CHECK(log.count == 1 && log.received[0] == &log.initial);
    if (MAX_EVENTS > 1) {
        Framework_Step();
        CHECK(log.count == 2 && log.received[1] == &log.queued);
    }
    size_t before_follow_up = log.count;
    Framework_Step();
    CHECK(log.count == before_follow_up + 1);
    CHECK(log.received[before_follow_up] == &log.follow_up);
    return EXIT_SUCCESS;
}

static unsigned int last_idle_calls;

static void count_last_idle(void)
{
    ++last_idle_calls;
}

static int test_idle_queue(void)
{
    for (size_t i = 1; i < MAX_IDLE_EVENTS; ++i) {
        CHECK(Framework_idle_add(count_idle).event_type == EVT_OK);
    }
    CHECK(Framework_idle_add(count_last_idle).event_type == EVT_OK);
    CHECK(Framework_idle_add(count_idle).event_type == IDLE_QUEUE_FULL);

    for (size_t round = 0; round < 2; ++round) {
        for (size_t i = 1; i < MAX_IDLE_EVENTS; ++i) {
            Framework_Step();
            CHECK(idle_calls == round * (MAX_IDLE_EVENTS - 1) + i);
            CHECK(last_idle_calls == round);
        }
        Framework_Step();
        CHECK(idle_calls == (round + 1) * (MAX_IDLE_EVENTS - 1));
        CHECK(last_idle_calls == round + 1);
    }
    return EXIT_SUCCESS;
}

static unsigned int middle_idle_calls;

static void count_middle_idle(void)
{
    ++middle_idle_calls;
}

static int test_idle_delete(void)
{
    if (MAX_IDLE_EVENTS < 4) {
        puts("Requires at least four idle slots.");
        return test_skipped;
    }

    CHECK(Framework_idle_add(count_idle).event_type == EVT_OK);
    CHECK(Framework_idle_add(count_middle_idle).event_type == EVT_OK);
    CHECK(Framework_idle_add(count_idle).event_type == EVT_OK);
    CHECK(Framework_idle_add(count_last_idle).event_type == EVT_OK);

    Framework_Step();
    Framework_Step();
    CHECK(idle_calls == 1 && middle_idle_calls == 1 && last_idle_calls == 0);

    CHECK(Framework_idle_del(count_idle));
    CHECK(!Framework_idle_del(count_idle));
    Framework_Step();
    CHECK(idle_calls == 1 && middle_idle_calls == 1 && last_idle_calls == 1);
    Framework_Step();
    CHECK(idle_calls == 1 && middle_idle_calls == 2 && last_idle_calls == 1);

    CHECK(Framework_idle_del(count_last_idle));
    Framework_Step();
    CHECK(middle_idle_calls == 3 && last_idle_calls == 1);
    CHECK(Framework_idle_del(count_middle_idle));
    Framework_Step();
    CHECK(idle_calls == 1 && middle_idle_calls == 3 && last_idle_calls == 1);

    CHECK(Framework_idle_add(count_idle).event_type == EVT_OK);
    Framework_Step();
    CHECK(idle_calls == 2);
    return EXIT_SUCCESS;
}

static jmp_buf loop_done;
static unsigned int loop_events;

static void finish_loop(void)
{
    CHECK(loop_events == 1);
    longjmp(loop_done, 1);
}

static int test_framework_loop(void)
{
    CHECK(Subscriber_publish(NORMAL_EVT_0, count_event, &loop_events, 1).event_type == EVT_OK);
    CHECK(Event_publish(NORMAL_EVT_0, NULL).event_type == EVT_OK);
    CHECK(Framework_idle_add(finish_loop).event_type == EVT_OK);

    if (setjmp(loop_done) == 0) {
        Framework_loop();
        CHECK(0 && "Framework_loop unexpectedly returned");
    }
    return EXIT_SUCCESS;
}

static int front_samples[MAX_EVENTS];

static void record_front_event(const event_t *evt, void *context)
{
    size_t *received = context;

    CHECK(evt->event_type == NORMAL_EVT_0);
    CHECK(evt->priv == &front_samples[MAX_EVENTS - 1U - *received]);
    ++*received;
}

static int test_pushfront(void)
{
    size_t received = 0;

    CHECK(Subscriber_publish(NORMAL_EVT_0, record_front_event, &received, 1).event_type == EVT_OK);
    for (size_t i = 0; i < MAX_EVENTS; ++i) {
        front_samples[i] = (int)i;
        CHECK(Event_pushfront(NORMAL_EVT_0, &front_samples[i]).event_type == EVT_OK);
    }
    CHECK(Event_pushfront(NORMAL_EVT_0, &front_samples[0]).event_type == RINGBUF_FULL);

    for (size_t i = 0; i < MAX_EVENTS; ++i) {
        Framework_Step();
        CHECK(received == i + 1U);
    }
    Framework_Step();
    CHECK(received == MAX_EVENTS);
    return EXIT_SUCCESS;
}

static unsigned int logout_first_calls;
static unsigned int logout_second_calls;
static unsigned int logout_third_calls;

static void logout_first(const event_t *evt, void *context)
{
    (void)evt;
    (void)context;
    ++logout_first_calls;
    (void)Subscriber_logout(2);
}

static void logout_count(const event_t *evt, void *context)
{
    (void)evt;
    ++*(unsigned int *)context;
}

static int test_logout_during_dispatch(void)
{
    if (MAX_SUBSCRIBERS < 3) {
        puts("Requires at least three subscription slots.");
        return test_skipped;
    }

    CHECK(Subscriber_publish(NORMAL_EVT_0, logout_first, NULL, 1).event_type == EVT_OK);
    CHECK(Subscriber_publish(NORMAL_EVT_0, logout_count, &logout_second_calls, 2).event_type == EVT_OK);
    CHECK(Subscriber_publish(NORMAL_EVT_0, logout_count, &logout_third_calls, 1).event_type == EVT_OK);

    CHECK(Event_publish(NORMAL_EVT_0, NULL).event_type == EVT_OK);
    Framework_Step();
    CHECK(logout_first_calls == 1);
    CHECK(logout_second_calls == 0);
    CHECK(logout_third_calls == 1);

    /* The removed slot must stay gone after the deferred compaction. */
    CHECK(Event_publish(NORMAL_EVT_0, NULL).event_type == EVT_OK);
    Framework_Step();
    CHECK(logout_first_calls == 2);
    CHECK(logout_second_calls == 0);
    CHECK(logout_third_calls == 2);

    CHECK(Subscriber_publish(NORMAL_EVT_0, logout_count, &logout_second_calls, 3).event_type == EVT_OK);
    CHECK(Event_publish(NORMAL_EVT_0, NULL).event_type == EVT_OK);
    Framework_Step();
    CHECK(logout_first_calls == 3);
    CHECK(logout_second_calls == 1);
    CHECK(logout_third_calls == 3);
    return EXIT_SUCCESS;
}

static int test_framework_sleep(void)
{
    unsigned int calls = 0;

    CHECK(Subscriber_publish(NORMAL_EVT_0, count_event, &calls, 1).event_type == EVT_OK);
    CHECK(Event_publish(NORMAL_EVT_0, NULL).event_type == EVT_OK);
    Framework_sleep();
    Framework_Step();
    CHECK(calls == 1);

    Framework_sleep();
    CHECK(calls == 1);
    return EXIT_SUCCESS;
}

/* Use a fresh process so each case calls Framework_init() once. */
static int run_case_process(const char *program, const char *name)
{
#ifdef _WIN32
    const char *const arguments[] = { "test_v0.3.0", name, NULL };
    intptr_t status = _spawnvp(_P_WAIT, program, arguments);
    if (status == -1) {
        perror("Could not start test process");
        return EXIT_FAILURE;
    }
    return (int)status;
#else
    char *const arguments[] = { "test_v0.3.0", (char *)name, NULL };
    pid_t child;
    int error = posix_spawnp(&child, program, NULL, NULL, arguments, environ);
    if (error != 0) {
        fprintf(stderr, "Could not start %s: %s\n", name, strerror(error));
        return EXIT_FAILURE;
    }

    int status;
    pid_t finished;
    do {
        finished = waitpid(child, &status, 0);
    } while (finished == -1 && errno == EINTR);
    if (finished == -1) {
        perror("Could not wait for test process");
        return EXIT_FAILURE;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : EXIT_FAILURE;
#endif
}

int main(int argc, char **argv)
{
    static const struct {
        const char *name;
        int (*run)(void);
    } cases[] = {
        { "queue_full", test_queue_full },
        { "queue_empty", test_queue_empty },
        { "no_subscribers", test_no_subscribers },
        { "multiple_subscribers", test_multiple_subscribers },
        { "subscriber_pool_full", test_subscriber_pool_full },
        { "subscriber_logout", test_subscriber_logout },
        { "logout_during_dispatch", test_logout_during_dispatch },
        { "republish", test_republish },
        { "idle_queue", test_idle_queue },
        { "idle_delete", test_idle_delete },
        { "framework_loop", test_framework_loop },
        { "framework_sleep", test_framework_sleep },
        {"test_pushfront",test_pushfront}
    };
    const size_t case_count = sizeof(cases) / sizeof(cases[0]);

    if (argc == 1) {
        size_t failed = 0;
        size_t skipped = 0;
        for (size_t i = 0; i < case_count; ++i) {
            const char *name = cases[i].name;
            int status = run_case_process(argv[0], name);
            if (status == test_skipped) {
                printf("SKIP %s\n", name);
                ++skipped;
            } else if (status != EXIT_SUCCESS) {
                fprintf(stderr, "FAIL %s (exit code %d)\n", name, status);
                ++failed;
            }
        }
        printf("\n%zu passed, %zu skipped, %zu failed\n",
               case_count - skipped - failed, skipped, failed);
        return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    if (argc == 2) {
        for (size_t i = 0; i < case_count; ++i) {
            if (strcmp(argv[1], cases[i].name) != 0) {
                continue;
            }
            Framework_init();
#ifdef SYS_1MS_WAKEUP
            CHECK(wakeup_config_calls == 1);
#endif
            int status = cases[i].run();
#ifdef SYS_1MS_WAKEUP
            CHECK(wakeup_config_calls == 1);
#endif
            if (status == EXIT_SUCCESS) {
                printf("PASS %s\n", cases[i].name);
            }
            return status;
        }
    }

    fprintf(stderr, "Usage: %s [CASE]\n", argv[0]);
    fputs("Available cases:\n", stderr);
    for (size_t i = 0; i < case_count; ++i) {
        fprintf(stderr, "  %s\n", cases[i].name);
    }
    return EXIT_FAILURE;
}
