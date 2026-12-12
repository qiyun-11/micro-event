# Minimal Event Bus Architecture

Minimal Event Bus processes asynchronous events in the main loop of a bare-metal MCU. Interrupt service routines (ISRs) and application code share the same event queue. The main loop dequeues each event and calls matching callbacks in table order. Storage for the event queue, subscriber table, and Idle table is allocated at build time. The subscriber and Idle tables each support runtime registration or an application-defined static table.

## How the framework runs

1. **Startup.** Any selected static tables are defined in the application source. Call `Framework_init()` once at startup. For dynamic tables, use `Subscriber_publish()` to register subscribers and `Framework_idle_add()` to register idle hooks. Enable interrupt sources that publish events after initialization and dynamic registration. Then enter `Framework_loop()` or call `Framework_Step()` from the application's own main loop.
2. **Publishing.** `Event_publish(type, priv)` appends an event at the tail. `Event_pushfront(type, priv)` inserts an event at the head. Both copy an `event_t` and update the queue indices and count inside a critical section. `EVT_OK` means the event was enqueued, and the main loop runs subscriber callbacks later.
3. **Dispatch.** Each call to `Framework_Step()` calls `Queue_pop()` once. When an event is available, `Framework_Step()` passes its address to `dispatcher()`. For a dynamic table, dispatch visits registered slots in registration order. For a static table, it visits all configured slots in array order. When the type matches and the callback is present, the dispatcher passes the current event's address and the context stored in the subscription. If no matching callback can run, the event is consumed and the step returns.
4. **Idle.** When dequeueing returns `RINGBUF_EMPTY`, `Framework_Step()` checks the next idle slot. It calls the hook if present, then returns. In dynamic mode, the cursor wraps across registered slots. The idle step returns immediately when none are registered. The static cursor wraps across the configured slots. A continuously nonempty event queue defers idle hooks.

Suppose A, B, and C subscribe to the same type in that order and B has no callback. Dispatch calls A and then C, skipping B. An event A publishes with `Event_publish()` goes to the tail, and tail inserts retain FIFO order. If A calls `Event_pushfront()`, the new event goes to the head for the next dequeue after all the current event's callbacks finish. With consecutive head inserts, the most recently inserted event comes out first. Callbacks for the same event share the main-loop stack.

## Module responsibilities

| Module | Responsibilities |
| --- | --- |
| [Event types](../core/event.h) | Defines `eventType_t`, `event_t`, and the `event_make()` constructor. An event contains a type and a `void *priv` payload pointer. |
| [Framework API](../core/framework.h) / [main loop](../core/framework.c) | Provides initialization, head and tail publishing, and registration and removal for dynamic tables. `Framework_Step()` handles one event or checks one idle slot. `Framework_loop()` calls it repeatedly. |
| [Queue management](../core/queue.c) | Owns the global event queue, protects queue operations with a critical section, and handles the reserved event type. Manages registration, removal, and polling for a dynamic Idle table and reads the application-defined table in static mode. |
| [Ring buffer](../include/queue_ringbuf.c) | Stores fixed-size events and measures capacity and occupancy in events. Its indices wrap with `size - 1` as a bitmask. A tail insert advances `tail`, a dequeue advances `head`, and a head insert moves `head` back with `(head - 1u) & (size - 1u)` and writes to that slot. A full queue rejects either kind of insert and retains existing events in order. |
| [Subscription management](../core/subscriber.c) | Appends dynamic entries and compacts them in place on group removal, preserving registration order. In static mode, it exposes the application-defined subscriber table and its compile-time slot count. |
| [Dispatcher](../core/dispatcher.c) | Visits subscriber slots according to the selected mode, matches event types, and calls non-null callbacks. Dispatch and application callbacks run outside the queue's critical section. |
| [Cortex-M3 port](../port/cortex_m3/porting.h) | Uses the STM32F1 CMSIS interface to save and restore `PRIMASK`. Each entry returns the original state for its matching exit to restore, which supports nesting. |
| [Static configuration](../config.h) | Sets the event queue capacity and both table slot counts. Selects the mode for each table independently. |
| [Single-header generator](../tools/generate_single_header.py) | Generates `micro_event.h` from the multi-file sources and STM32F1 port. It identifies the public API from the function declarations in `framework.h`. |

## Single-header build

The v0.3.0 STM32F1 release ships [`micro_event.h`](../micro_event.h). Define `MICRO_EVENT_IMPLEMENTATION` before including it in one C translation unit. Other units can include the header directly. The implementation unit needs a separate [`config.h`](../config.h) and the STM32F1 device headers. Use either this implementation unit or the multi-file implementation in a given build target.

Public functions declared in `framework.h` retain external linkage. Other framework functions are declared `static inline` in the implementation section, so the compiler can decide which calls to inline. The dispatcher works with the current event in `Framework_Step()`. After editing the multi-file sources, run `python tools/generate_single_header.py` from the project root to regenerate the header. Use `--check` to verify it.

## Usage conventions

### Capacity, event IDs, and return values

| Setting | Default | Unit |
| --- | ---: | --- |
| `MAX_EVENTS` | 8 | Complete events that can wait in the queue at the same time |
| `MAX_SUBSCRIBERS` | 8 | Subscription slots. Multiple slots may subscribe to the same event type. |
| `MAX_IDLE_EVENTS` | 8 | Persistent idle hook slots |

- **Use a power of two from 1 through 128 for the event queue capacity.** Its indices wrap using a bitmask, and both `size` and `count` are `uint8_t`. The subscription and idle tables each support capacities from 1 through 255.
- **Use event IDs from 0 through 254 and reserve 255.** Publish and subscribe to assigned application event types. Assign new types unused IDs and avoid framework status codes.
- **Check the returned object's `event_type`.** Either publish operation returns `EVT_OK` on success or `RINGBUF_FULL` when the queue is full. `RINGBUF_EMPTY` denotes an empty dequeue. Passing it to `Event_publish()` or `Event_pushfront()` returns `EVENT_ERR`. Registration into a full dynamic subscriber or Idle table returns `SUBSCRIBER_POOL_FULL` or `IDLE_QUEUE_FULL`, respectively. Handle failures at the call site.

### Static subscriber and Idle tables

Enable either option independently in `config.h`. Use that configuration
throughout the application and framework. Define each selected table once in
an application C file with `const` and external linkage. Include
`framework.h` for a multi-file build or `micro_event.h` for a single-header build.

| Option | Application definition | APIs unavailable in static mode |
| --- | --- | --- |
| `USE_CONST_SUB_POOL` | `const subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS]` | `Subscriber_publish()`, `Subscriber_logout()` |
| `USE_CONST_IDLE_POOL` | `const IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS]` | `Framework_idle_add()`, `Framework_idle_del()` |

In dynamic mode, each configured value is a capacity limit and traversal uses
the number of registered entries. Each dispatch scans all `MAX_SUBSCRIBERS`
static subscriber slots in array order and skips null callbacks. Each idle
step checks one static Idle slot and advances the cursor even when the hook is
null. The cursor wraps at `MAX_IDLE_EVENTS`. For a static Idle table with no
hooks, set `MAX_IDLE_EVENTS` to 1 and initialize it with `{NULL}`. A subscriber's
`priv` supplies the callback context and can point to writable application data.
[Configuration and C example](../README.md#static-subscriber-and-idle-tables)

### Dynamic subscriptions and idle hooks

| API | Behavior |
| --- | --- |
| `Subscriber_publish(type, handler, context, id)` | Appends a subscription. The caller chooses the `uint8_t id` group ID. Subscriptions for different events or callbacks can share a group ID. Dispatch matches the event type. |
| `Subscriber_logout(id)` | Removes every subscription with the group ID and returns the number removed. Returns `0` when no entries match. |
| `Framework_idle_add(fn)` | Appends an idle hook. Polling runs in registration order. Passing `NULL` returns `NULL_PTR_ERR`. |
| `Framework_idle_del(fn)` | Removes every idle slot matching the function pointer and returns the number removed as `uint8_t`. Returns `0` when no entries match. |

Both dynamic tables use compact arrays. Registration appends at the end. Removal compacts the table in place in one pass and keeps the remaining entries in registration order. Idle polling resumes with the first remaining hook in the old polling order, starting at the old cursor.

On successful registration, the returned `priv` points to the assigned slot. Removing a subscription can relocate other entries, so discard any cached slot pointers after calling `Subscriber_logout()`. Keep the application-chosen group ID for later removal.

### Callbacks and payload lifetime

The callback signature is `void handler(const event_t *evt, void *context)`. `evt->priv` points to the current event's payload, and `context` is the pointer stored in `subscriber_t.priv` through dynamic registration or static table initialization. Multiple subscribers can share one callback and pass their own device instances. The callback's `evt` pointer is valid for the duration of the call. The object referenced by the registration context must remain valid whenever a callback uses it.

v0.2.0 removes `subscriber_t.last_payload`. If your application used to poll the subscription handle for the latest payload, register a callback that copies the value you need from `evt->priv` into application state referenced by `context`. Read the saved value from that state when needed.

The queue copies the event structure, whose payload pointer refers to an object managed by the publisher. Publishing a `NULL` payload is allowed. Keep any payload object valid until all callbacks that use it finish reading it. If the application continues using the same object after a callback returns, the publisher must keep it valid until the last read. The address of a local variable in a publishing function becomes invalid when the variable goes out of scope. If an ISR reuses the same buffer before dispatch, subscribers see the new contents.

### Concurrency and low power

- Call `Framework_init()` once per startup. Use the same main-loop context to update dynamic subscriptions and idle hooks, for example between calls to `Framework_Step()`. An ISR may preempt the main loop and publish via `Event_publish()` or `Event_pushfront()`. Update the subscription and idle tables outside dispatch. The dispatcher reads the slot count once and accesses only indices below that count. The queue critical section uses `PRIMASK` to mask ordinary interrupts. The queue access contract excludes NMI and HardFault handlers.
- The main loop processes the next event after subscriber callbacks or idle hooks return. Long-running work delays subsequent dispatch while ISRs can continue filling the queue.
- The application can sleep from an idle hook. If an ISR enqueues an event after the main loop sees an empty queue and before the hook enters sleep, the event stays queued and may wait until the next hardware wakeup. With `SYS_1MS_WAKEUP` enabled on the STM32F1 port, `Framework_init()` configures SysTick and the application must provide `SysTick_Handler()`. Disable the option in `config.h` when the application manages SysTick.

## v0.3.0 latency benchmark

On the STM32F103ZE at 72 MHz with ARMCC 5 and one subscriber, the multi-file `-O2` baseline averaged **449.778 cycles**. The release's `all_static_inline` build averaged **274.250 cycles (3.809 µs)**, a cumulative reduction of **39.03%**. Bare-metal flag polling averaged **74.000 cycles (1.028 µs)**. These figures cover the path from the ISR publish or flag operation to the GPIO write, including time spent waiting for the main loop. The distribution is sensitive to when TIM2 interrupts relative to the main loop's queue check. [Benchmark report and CSV samples](../test/benchmark/isr-to-gpio-latency/isr-to-gpio-latency.md)

Build the [framework test bench](../test/benchmark/isr-to-gpio-latency/testbench/tb_benchmark.c) and the [bare-metal test bench](../test/benchmark/isr-to-gpio-latency/testbench/tb_without_framework.c) as separate targets.
The framework bench uses the board's `SysTick_Handler()` when `SYS_1MS_WAKEUP` is enabled. The bare-metal bench provides its own handler.

The [RFC](rfc/RCF%5Bbefore%20v0.3.0%5D.md) also lists separate publish and dispatch timings, a matched v0.2.2 and v0.3.0 RAM and Flash comparison, and head-insert latency under backlog for later benchmarking.

## STM32F103ZE memory footprint

With ARMCC 5 and eight slots each for the event queue, subscriber table, and
Idle table, enabling both static tables reduced framework RAM from **199 B**
to **69 B**, saving **130 B (65.33%)**. The dynamic tables use 96 B for
subscribers, 32 B for Idle callbacks, and two 1 B counters. The static build
keeps the 68 B event queue and 1 B Idle cursor in RAM. Its tables total 128 B
in Flash.

With the event queue still at eight slots, reducing both static tables from
eight slots to one leaves framework RAM at **69 B** and reduces their Flash
footprint from 128 B to 16 B. Framework RAM counts the framework's data
symbols. The sample buffer and reserved stack are included in total image RAM.
[Memory benchmark and three linker maps](../test/benchmark/stm32f103-memory/memory-usage.md)

## Unimplemented features and design scope

- **Runtime reinitialization.** Call `Framework_init()` once at startup.
- **Porting and board-specific sleep.** The repository provides a critical-section implementation for STM32F1 and Cortex-M3. Other targets, such as Cortex-M0, require a corresponding port. The application provides the board's wake sources, sleep instructions, and power settings.
- **Scheduling and timing.** The framework uses a cooperative main loop, a shared call stack, and static storage. Preemptive task scheduling, separate task stacks, dynamic allocation, and software timers are outside its scope.

## Additional calling conventions

- **Startup and registration.** Call `Framework_init()` once, complete any initial dynamic registrations and check their results, then enable interrupt sources that publish events. Update dynamic tables from the main loop between steps. Duplicate registrations occupy separate slots and may run the same callback more than once. [Framework initialization](../core/framework.c#L10) · [Subscriber registration](../core/framework.c#L35)
- **Publishing and consuming.** Application code, callbacks, and ordinary maskable ISRs can enqueue events through `Event_publish()` or `Event_pushfront()`. Run `Framework_loop()` or call `Framework_Step()` from a single execution context. Application code and ISRs should avoid calling `Queue_pop()`, `dispatcher()`, or the global queue's underlying `ringbuf_*` functions directly. Those calls can remove events awaiting dispatch, trigger recursive dispatch, or bypass the critical section. `PRIMASK` leaves NMI and HardFault outside this protection. Pair each critical-section entry with an exit that restores the value saved by that entry. [Queue access](../core/queue.c#L20) · [Framework step](../core/framework.c#L22) · [Critical section](../port/cortex_m3/porting.h#L4)
- **Return values and queue overload.** `EVT_OK` means the event was enqueued. If no subscriber matches, the event is consumed normally. `RINGBUF_FULL` means the new event was rejected and existing queue contents and their order were retained. The publisher decides whether to drop it, log it, or retry later. ISRs and main-loop callbacks should avoid retrying in a loop while waiting for space, because freeing space depends on the main loop continuing to dequeue events. [Publishing](../core/framework.h#L11) · [Full queue handling](../include/queue_ringbuf.c#L21)
- **Payloads and context.** Define the payload type, its alignment, and whether `NULL` is allowed for each application event type. Enqueueing copies the `event_t`, which holds a pointer to the payload. The publisher must keep the referenced buffer valid until all reads finish and coordinate reuse by an ISR or DMA. The callback's `evt` address is valid for that call. Keep the object referenced by `context` valid throughout its use. Subscribers to the same event share its payload. Treat it as read-only by default and agree on read and write ordering before allowing modifications. [Event layout](../core/event.h#L23) · [Queue copy](../include/queue_ringbuf.c#L26) · [Dispatch](../core/dispatcher.c#L7)
- **Null callbacks.** A registration with `handler == NULL` still occupies a slot. Dispatch skips that slot. An application that shares its saved payload state with an ISR must synchronize access. [Subscription registration](../core/subscriber.c#L33) · [Dispatch](../core/dispatcher.c#L9)
- **Callback duration and sleep.** Subscriber callbacks and idle hooks should return promptly and avoid waiting for an event that the same main loop must dispatch later. Idle hooks may be starved while the event queue remains nonempty. Use an independent time source for periodic work. If an ISR enqueues an event after the empty check and before `WFI`, the event stays queued until the next effective wakeup. When relying on SysTick as a fallback, verify that it wakes the actual board in the intended sleep mode. [Framework initialization](../core/framework.c#L10) · [Concurrency and low power](#concurrency-and-low-power)
