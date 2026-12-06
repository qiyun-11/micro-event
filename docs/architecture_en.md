# Minimal Event Bus Architecture

Minimal Event Bus processes asynchronous events in the main loop of a bare-metal MCU. Interrupt service routines (ISRs) and application code enqueue events in the same FIFO. The main loop dequeues each event and calls matching subscriber callbacks in registration order. The event queue, subscription table, and idle hook table are all statically allocated.

## How the framework runs

1. **Startup.** The application calls `Framework_init()` once, then calls `Subscriber_publish()` to register subscribers and `Queue_idle_add()` to register persistent idle hooks. After initialization and registration, enable interrupt sources that publish events. Then enter `Framework_loop()` or call `Framework_Step()` from the application's own main loop.
2. **Publishing.** `Event_publish(type, priv)` constructs an `event_t` and passes it to `Queue_push()`. Each push copies one complete event and updates the write index and count inside a critical section. A return value of `EVT_OK` means the event was enqueued. The main loop runs subscriber callbacks later.
3. **Dispatch.** Each call to `Framework_Step()` calls `Queue_pop()` once. When an event is available, `dispatcher()` visits registered slots in registration order. When the event type matches and the slot has a callback, the dispatcher passes that callback the address of the current event and the context supplied at registration. If no matching callback can run, the event is consumed and the step returns.
4. **Idle.** When dequeueing returns `RINGBUF_EMPTY`, `Framework_Step()` checks the next slot in the idle hook table. It calls the hook if the slot contains one, then returns. The index wraps across the full configured table. Each call runs at most one idle hook, and a continuously nonempty event queue defers idle hooks.

Suppose A, B, and C subscribe to the same type in that order and B has no callback. Dispatch calls A and then C, skipping B. An event that A publishes from its callback joins the tail of the queue. The main loop can dequeue it after the current dispatch finishes. Events are processed in enqueue order, and callbacks for the same event share the main-loop stack.

## Module responsibilities

| Module | Responsibilities |
| --- | --- |
| [Event types](../core/event.h) | Defines `eventType_t`, `event_t`, and the `event_make()` constructor. An event contains a type and a `void *priv` payload pointer. |
| [Framework API](../core/framework.h) / [main loop](../core/framework.c) | Provides initialization, publishing, and subscription entry points. `Framework_Step()` handles one event or checks one idle slot. `Framework_loop()` calls it repeatedly. |
| [Queue management](../core/queue.c) | Owns the global event queue and the separate idle hook table. Protects enqueueing and dequeueing with a critical section, handles the reserved event type, and manages idle hook registration and polling. |
| [Ring buffer](../include/queue_ringbuf.c) | Stores fixed-size events and measures capacity and occupancy in events. Its read and write indices wrap using capacity minus one as a bitmask. A full queue retains existing events and rejects the new one. |
| [Subscription management](../core/subscriber.c) | Copies each registration into a static table, assigns slots in registration order, tracks the number of registered slots, and returns the address of the assigned slot. |
| [Dispatcher](../core/dispatcher.c) | Visits registered subscribers, matches event types, and calls non-null callbacks. Dispatch and application callbacks run outside the queue's critical section. |
| [Cortex-M3 port](../port/cortex_m3/porting.h) | Uses the STM32F1 CMSIS interface to save and restore `PRIMASK`. Each entry returns the original state for its matching exit to restore, which supports nesting. |
| [Static configuration](../config.h) | Sets the capacities of the event queue, subscription table, and idle hook table independently. |

## Usage conventions

### Capacity, event IDs, and return values

| Setting | Default | Unit |
| --- | ---: | --- |
| `MAX_EVENTS` | 16 | Complete events that can wait in the queue at the same time |
| `MAX_SUBSCRIBERS` | 16 | Persistent subscription slots. Multiple slots may subscribe to the same event type. |
| `MAX_IDLE_EVENTS` | 8 | Persistent idle hook slots |

- **Use a power of two from 1 through 128 for the event queue capacity.** Its indices wrap using a bitmask, and both `size` and `count` are `uint8_t`. The default capacity holds 16 complete events.
- **Use event IDs from 0 through 254 and reserve 255.** Assign new application event types unused IDs and avoid values already assigned to framework status codes.
- **Check the returned object's `event_type`.** A successful enqueue returns `EVT_OK`. A full queue returns `RINGBUF_FULL`. `RINGBUF_EMPTY` is reserved for dequeueing from an empty queue. Passing it to `Event_publish()` or `Queue_push()` returns `EVENT_ERR`. A full subscription table returns `SUBSCRIBER_POOL_FULL`, and a full idle hook table returns `IDLE_QUEUE_FULL`. Handle failures at the call site. Queue errors can be reported directly to the caller.
- **Publish and subscribe only to assigned application event types.** The dispatcher visits registered slots only. Reserving 255 is a project convention that can be retained as needed.

### Subscription handles and payload lifetime

On success, `Subscriber_publish(type, handler, context)` returns an object whose `priv` points to the subscription slot. Store it as a `const subscriber_t *` handle. The callback signature is `void handler(const event_t *evt, void *context)`. `evt->priv` points to the current event's payload, and `context` is the pointer stored in `subscriber_t.priv` at registration. Multiple subscribers can share one callback and pass their own device instances. The callback's `evt` pointer is valid for the duration of the call. The object referenced by the registration context must remain valid whenever a callback uses it.

v0.2.0 removes `subscriber_t.last_payload`. If your application used to poll the subscription handle for the latest payload, register a callback that copies the value you need from `evt->priv` into application state referenced by `context`. Read the saved value from that state when needed.

The queue copies the event structure, whose payload pointer refers to an object managed by the publisher. Publishing a `NULL` payload is allowed. Keep any payload object valid until all callbacks that use it finish reading it. If the application continues using the same object after a callback returns, the publisher must keep it valid until the last read. The address of a local variable in a publishing function becomes invalid when the variable goes out of scope. If an ISR reuses the same buffer before dispatch, subscribers see the new contents.

### Concurrency and low power

- Call `Framework_init()` once per startup. Complete registration during initialization and keep the subscription table stable while running. Consume events from a single execution context. Either run `Framework_loop()` or call `Framework_Step()` from your own main loop. Each step handles one event or checks one idle slot. Application code and ordinary maskable ISRs may publish events. The current port uses `PRIMASK` to mask ordinary interrupts. The queue access contract excludes NMI and HardFault handlers.
- The main loop processes the next event after subscriber callbacks or idle hooks return. Long-running work delays subsequent dispatch while ISRs can continue filling the queue.
- The application can enter a platform sleep mode from an idle hook. The current design allows an ISR to enqueue an event and return after the main loop sees an empty queue but before the idle hook enters sleep. The event stays queued and may be delayed until the next hardware wakeup. If a periodic fallback is needed, the application can configure a wake source such as SysTick.

## Unimplemented features and design scope

- **Runtime subscription changes.** Registration takes place at startup. Unsubscribing, removing idle hooks, and reinitializing at runtime are unimplemented. Registered slots remain valid for the duration of the run.
- **Porting and board-specific sleep.** The repository provides a critical-section implementation for STM32F1 and Cortex-M3. Other targets, such as Cortex-M0, require a corresponding port. The application provides the board's wake sources, sleep instructions, and power settings.
- **Scheduling and timing.** The framework uses a cooperative main loop, a shared call stack, and static storage. Preemptive task scheduling, separate task stacks, dynamic allocation, and software timers are outside its scope.

## Additional calling conventions

- **Startup and registration.** Call `Framework_init()` once, register subscribers and idle hooks, and check each result before enabling interrupt sources that publish events. Populate both tables during startup from the same execution context. Keep the subscription slots and registration count stable during operation. Duplicate registrations occupy separate slots and can cause the same callback to run multiple times. [Framework initialization](../core/framework.c#L6) · [Subscriber registration](../core/subscriber.c#L27)
- **Publishing and consuming.** Application code, callbacks, and ordinary maskable ISRs can enqueue events through `Event_publish()`. Run `Framework_loop()` or call `Framework_Step()` from a single execution context. Application code and ISRs should avoid calling `Queue_pop()`, `dispatcher()`, or the global queue's underlying `ringbuf_*` functions directly. Those calls can remove events awaiting dispatch, trigger recursive dispatch, or bypass the critical section. `PRIMASK` leaves NMI and HardFault outside this protection. Pair each critical-section entry with an exit that restores the value saved by that entry. [Queue access](../core/queue.c#L20) · [Framework step](../core/framework.c#L18) · [Critical section](../port/cortex_m3/porting.h#L4)
- **Return values and queue overload.** `EVT_OK` means the event was enqueued. If no subscriber matches, the event is consumed normally. `RINGBUF_FULL` means the new event was rejected and existing FIFO contents were retained. The publisher decides whether to drop it, log it, or retry later. ISRs and main-loop callbacks should avoid retrying in a loop while waiting for space, because freeing space depends on the main loop continuing to dequeue events. [Publishing](../core/framework.h#L13) · [Full queue handling](../include/queue_ringbuf.c#L21)
- **Payloads and context.** Define the payload type, its alignment, and whether `NULL` is allowed for each application event type. Enqueueing copies only the pointer. The publisher must keep the buffer valid until all reads finish and coordinate reuse by an ISR or DMA. The callback's `evt` address is valid for that call. Keep the object referenced by `context` valid throughout its use. Subscribers to the same event share its payload. Treat it as read-only by default and agree on read and write ordering before allowing modifications. [Event layout](../core/event.h#L23) · [Queue copy](../include/queue_ringbuf.c#L26) · [Dispatch](../core/dispatcher.c#L7)
- **Subscription handles and null callbacks.** Read the returned `priv` only after registration returns `EVT_OK` and store it as a `const subscriber_t *`. A registration with `handler == NULL` still occupies a slot. Dispatch skips that slot. If the application shares its own saved payload state with an ISR, it is responsible for synchronizing access. [Registration](../core/subscriber.c#L27) · [Dispatch](../core/dispatcher.c#L9)
- **Callback duration and sleep.** Subscriber callbacks and idle hooks should return promptly and avoid waiting for an event that the same main loop must dispatch later. Idle hooks may be starved while the event queue remains nonempty. Use an independent time source for periodic work. If an ISR enqueues an event after the empty check and before `WFI`, the event stays queued until the next effective wakeup. When relying on SysTick as a fallback, verify that it wakes the actual board in the intended sleep mode. [Main loop](../core/framework.c#L11) · [Concurrency and low power](#concurrency-and-low-power)
