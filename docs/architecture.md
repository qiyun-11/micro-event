# Minimal Event Bus 架构

Minimal Event Bus 在裸机 MCU 的主循环中处理异步事件。中断服务程序（ISR）或应用代码把事件放进同一个 FIFO，主循环取出事件后，依次通知订阅该类型的所有订阅者。事件队列、订阅表和空闲回调表都在编译期分配。

## 框架运行原理

1. **启动。** 应用调用一次 `Framework_init()`，随后用 `Subscriber_publish()` 注册订阅者，用 `Queue_idle_add()` 注册常驻 Idle Hook。初始化与注册完成后，再启用会发布事件的中断源，并进入 `Framework_loop()`。
2. **发布。** `Event_publish(type, priv)` 构造一个 `event_t` 并调用 `Queue_push()`。队列每次复制一个完整事件，在临界区内更新写索引和计数。返回 `EVT_OK` 表示已入队，订阅回调稍后由主循环执行。
3. **分发。** 主循环每轮调用一次 `Queue_pop()`。取到事件后，`dispatcher()` 按注册顺序遍历已注册的槽位。每遇到一个类型匹配的订阅者，先将 `evt.priv` 写入该槽的 `last_payload`。如果注册了回调，再将当前事件的地址和该订阅者的注册上下文传给回调。没有匹配项时，该事件完成出队，主循环继续运行。
4. **空闲。** 出队返回 `RINGBUF_EMPTY` 时，主循环从 Idle 表取下一个槽。槽内有回调就执行一次，空槽直接跳过，然后重新检查事件队列。轮询按配置的整张表回绕，每一轮主循环最多执行一个 Idle Hook。队列持续有事件时，Idle Hook 会推迟。

例如 A、B、C 按顺序订阅同一类型，B 的回调为空。一次分发的顺序是更新 A 并执行 A，更新 B，更新 C 并执行 C。A 在回调中发布的新事件追加到队尾，主循环完成本次分发后才有机会取出它。事件按入队顺序处理，同一事件的回调共享主循环栈。

## 模块职责

| 模块 | 职责 |
| --- | --- |
| [事件类型](../core/event.h) | 定义 `eventType_t`、`event_t` 和构造函数 `event_make()`。事件包含类型和一个 `void *priv` 载荷指针。 |
| [框架入口](../core/framework.h) / [主循环](../core/framework.c) | 组合初始化、公开发布和订阅入口，决定本轮执行事件分发还是空闲回调。 |
| [队列管理](../core/queue.c) | 持有全局事件队列和独立的 Idle 表。对事件入队、出队加临界区保护，处理保留类型，管理 Idle 注册与轮询。 |
| [环形缓冲区](../include/queue_ringbuf.c) | 存储定长事件，以事件个数维护容量和计数。读写索引用容量减一作为位掩码回绕，队满时保留已有事件并拒绝新事件。 |
| [订阅管理](../core/subscriber.c) | 将注册对象复制到静态订阅表，按注册顺序分配槽位，记录已注册数量，并将槽位地址返回给调用者。 |
| [分发器](../core/dispatcher.c) | 遍历已注册的订阅者，按类型匹配、更新匹配槽位的最新载荷并调用可选回调。分发和业务回调均在队列临界区之外运行。 |
| [Cortex-M3 Port](../port/cortex_m3/porting.h) | 通过 STM32F1 的 CMSIS 接口保存并恢复 `PRIMASK`。每次进入临界区都返回本次调用的原状态，由对应的退出操作恢复，支持嵌套。 |
| [静态配置](../config.h) | 配置可排队的事件数、订阅槽数和 Idle 槽数。三个容量分别作用于各自的数据结构。 |

## 使用约定

### 容量、事件编号与返回值

| 配置项 | 当前默认值 | 单位 |
| --- | ---: | --- |
| `MAX_EVENTS` | 16 | 同时等待处理的完整事件数 |
| `MAX_SUBSCRIBERS` | 16 | 常驻订阅槽数，同一事件类型可占用多个槽 |
| `MAX_IDLE_EVENTS` | 8 | 常驻 Idle 回调槽数 |

- **队列容量取 1～128 之间的 2 的幂。** 索引用位掩码回绕，`size` 与 `count` 均为 `uint8_t`。默认容量 16 可以保存 16 个完整事件。
- **事件编号约定为 0～254，255 保留。** 增加业务类型时选用未占用的编号，并避开已有框架状态值。
- **检查返回对象的 `event_type`。** 入队成功返回 `EVT_OK`，队满返回 `RINGBUF_FULL`。`RINGBUF_EMPTY` 专供出队表示队空，将它传给 `Event_publish()` 或 `Queue_push()` 会直接返回 `EVENT_ERR`。订阅表或 Idle 表注册满时，分别返回 `SUBSCRIBER_POOL_FULL` 或 `IDLE_QUEUE_FULL`。调用方当场处理失败，队列故障的报告无需再次入队。
- **只发布和订阅已分配的业务类型。** 分发器现在只遍历已注册槽，保留 255 是项目约定，可以按需要保留。
### 订阅句柄和载荷生命周期

`Subscriber_publish(type, handler, context)` 成功时，返回对象的 `priv` 指向订阅槽，可保存为 `const subscriber_t *` 句柄。回调签名为 `void handler(const event_t *evt, void *context)`。`evt->priv` 指向本次事件的载荷，`context` 是注册时存入 `subscriber_t.priv` 的指针。多个订阅者可以复用同一个回调，并各自传入自己的设备实例。回调中的 `evt` 指针仅在本次调用期间有效；注册上下文指向的对象应在使用它的回调期间保持有效。

`handle->last_payload` 在注册时为 `NULL`，每次匹配后指向最新载荷。空回调订阅者同样可以通过句柄读取该字段。若发布的载荷为 `NULL`，本次分发也会将该字段更新为 `NULL`。

队列复制事件结构体，载荷对象由发布方管理。发布时允许载荷为 `NULL`。有载荷时，对象应至少存活到最后一次使用，包括回调结束后通过句柄读取的时刻。发布函数中的局部变量离开作用域后地址即失效。若 ISR 在分发前复用同一块缓冲区，订阅者读到的是复用后的内容。

### 并发和低功耗

- `Framework_init()` 每次启动调用一次。注册在初始化阶段完成，运行期间订阅表保持稳定。主循环是全局事件队列的单一消费者，应用和普通可屏蔽 ISR 均可发布事件。当前 Port 以 `PRIMASK` 屏蔽普通中断，NMI 和 HardFault 不参与这套队列访问约定。
- 订阅回调和 Idle Hook 返回后，主循环才能处理下一个事件。耗时工作会延后后续分发，ISR 发布者仍可能继续填充队列。
- 应用可以在 Idle Hook 中执行平台休眠操作。当前设计允许这样的时序：主循环判空，ISR 入队并返回，随后 Idle Hook 执行休眠。此时队列保留该事件，处理可能推迟到下一次硬件唤醒。需要周期性兜底时，应用可自行配置 SysTick 等唤醒源。

## 未实现项与设计范围

- **运行期订阅变更。** 当前支持启动时注册。订阅注销、Idle Hook 删除和热重初始化均未提供，注册成功的槽位在本次运行期间持续有效。
- **平台移植与板级休眠。** 仓库提供 STM32F1 / Cortex-M3 的临界区实现。Cortex-M0 等其他目标需要对应的 Port；开发板的唤醒源、休眠指令及功耗配置由应用提供。
- **调度与定时。** 按项目设计，框架采用协作式主循环，共享调用栈，使用静态存储。抢占式任务调度、独立任务栈、动态内存分配和软件定时器均在框架职责之外。

## 补充
- 启动顺序与注册。 调用一次 Framework_init()，随后注册订阅者和 Idle Hook，检查每次返回值，再启用会发布事件的中断源，最后进入 Framework_loop()。两张表都在启动阶段由同一执行上下文注册。运行期间保持订阅槽和计数稳定。重复注册会占用多个槽，同一个回调也会因此执行多次。[framework.c (line 3)](D:/code/micro-events/core/framework.c:3) · [subscriber.c (line 39)](D:/code/micro-events/core/subscriber.c:39)

- 发布与消费。 应用、回调和普通可屏蔽 ISR 可以通过 Event_publish() 入队。`Framework_loop()` 是唯一消费者。应用和 ISR 应避免直接调用 Queue_pop()、`dispatcher()` 或全局队列底层的 ringbuf_*()，以免取走待分发事件、递归分发或绕过临界区。NMI 与 HardFault 不在 PRIMASK 的保护范围内。临界区进入与退出应成对使用，并恢复各次调用自己的保存值。[queue.c (line 20)](D:/code/micro-events/core/queue.c:20) · [framework.c (line 11)](D:/code/micro-events/core/framework.c:11) · [porting.h (line 4)](D:/code/micro-events/port/cortex_m3/porting.h:4)

- 返回值与过载。 EVT_OK 表示事件已入队。无匹配订阅者时，事件正常消费后结束。`RINGBUF_FULL` 表示拒绝这条新事件，原有 FIFO 内容保留。发布方负责决定丢弃、记录或稍后重试。ISR 和主循环回调里都应避免循环重试等空位，因为释放空位依赖主循环继续出队。[framework.h (line 13)](D:/code/micro-events/core/framework.h:13) · [queue_ringbuf.c (line 21)](D:/code/micro-events/include/queue_ringbuf.c:21)

- 事件载荷与上下文。 为每个业务类型约定载荷类型、对齐和是否允许 NULL。入队只复制指针，发布方要保证缓冲区在所有读取完成前有效，并协调 ISR 或 DMA 的复用时机。回调里的 evt 地址只在本次调用期间有效。注册 context 指向的对象应覆盖其使用期间。同一事件的多个订阅者共享载荷，默认按只读使用，确需修改时要事先约定读写顺序。[event.h (line 23)](D:/code/micro-events/core/event.h:23) · [queue_ringbuf.c (line 26)](D:/code/micro-events/include/queue_ringbuf.c:26) · [dispatcher.c (line 7)](D:/code/micro-events/core/dispatcher.c:7)

- 订阅句柄与 last_payload。 仅在注册返回 EVT_OK 后读取返回对象的 priv，把它保存为 const subscriber_t *。`last_payload` 保存最新一次匹配事件的指针，每次匹配都会覆盖，包括空回调和空载荷。初始 NULL 与收到空载荷都表现为 NULL。需要区分时由应用维护接收标志。默认在主循环上下文读取句柄，跨 ISR 共享时由应用负责同步和载荷生命周期。[subscriber.c (line 39)](D:/code/micro-events/core/subscriber.c:39) · [dispatcher.c (line 11)](D:/code/micro-events/core/dispatcher.c:11)

- 回调时长与休眠。 订阅回调和 Idle Hook 都应尽快返回，尤其不能等待由同一个主循环将来分发的事件。队列持续非空时，Idle Hook 可能一直得不到执行，周期任务应由独立时基驱动。按你已经接受的休眠设计，ISR 若在判空后、`WFI` 前完成入队，事件会留在队列里等待下一次有效唤醒。依赖 SysTick 兜底时，要在实际板卡和目标休眠模式下验证它确实能唤醒。[framework.c (line 11)](D:/code/micro-events/core/framework.c:11) · [architecture.md (line 53)](D:/code/micro-events/docs/architecture.md:53)