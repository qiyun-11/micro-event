# Minimal Event Bus 架构

Minimal Event Bus 在裸机 MCU 的主循环中处理异步事件。中断服务程序（ISR）或应用代码把事件放进同一个事件队列，主循环取出事件后，按订阅表顺序调用匹配的回调。事件队列、订阅表和 Idle 表的存储空间都在编译期确定。订阅表和 Idle 表可分别选择运行时注册或应用定义的静态表。

## 框架运行原理

1. **启动。** 静态表在应用源码中定义。启动时调用一次 `Framework_init()`。动态订阅表用 `Subscriber_publish()` 注册订阅者，动态 Idle 表用 `Framework_idle_add()` 注册回调。初始化和动态注册完成后，再启用会发布事件的中断源。应用可以进入 `Framework_loop()`，也可以在自己的主循环中调用 `Framework_Step()`。
2. **发布。** `Event_publish(type, priv)` 将事件追加到队尾，`Event_pushfront(type, priv)` 将事件插到队头。两者都复制一个 `event_t`，并在临界区内更新索引和计数。返回 `EVT_OK` 表示入队成功，回调稍后由主循环执行。
3. **分发。** `Framework_Step()` 每次调用一次 `Queue_pop()`。取到事件后，`Framework_Step()` 将当前事件的地址交给 `dispatcher()`，动态订阅表按注册顺序遍历已注册的槽，静态订阅表按数组下标遍历全部配置槽。事件类型匹配且回调非空时，分发器传入当前事件的地址和订阅条目保存的上下文。没有可调用的匹配回调时，该事件也会完成出队，本次调用随后返回。
4. **空闲。** 出队返回 `RINGBUF_EMPTY` 时，`Framework_Step()` 检查 Idle 表的下一个槽。有回调就执行一次，然后返回。动态表按已注册槽数回绕，尚无注册时直接返回。静态表按配置槽数回绕。队列持续有事件时，Idle Hook 会推迟。

例如 A、B、C 按顺序订阅同一类型，B 的回调为空。分发器依次调用 A 和 C 的回调，并跳过 B。A 在回调中通过 `Event_publish()` 发布的新事件追加到队尾，普通尾插按先进先出处理。如果 A 用 `Event_pushfront()`，新事件插到队头，等当前事件的全部回调执行完后优先取出。连续前插多个事件时，最后前插的事件先出队。同一事件的回调共享主循环栈。

## 模块职责

| 模块 | 职责 |
| --- | --- |
| [事件类型](../core/event.h) | 定义 `eventType_t`、`event_t` 和构造函数 `event_make()`。事件包含类型和一个 `void *priv` 载荷指针。 |
| [框架入口](../core/framework.h) / [主循环](../core/framework.c) | 提供初始化、队尾发布、队头发布、动态表的注册和删除接口，以及只在事件队列为空时休眠的 `Framework_sleep()`。`Framework_Step()` 每次处理一个事件或检查一个 Idle 槽，`Framework_loop()` 循环调用 `Framework_Step()`。 |
| [队列管理](../core/queue.c) | 持有全局事件队列，对尾插、前插、出队加临界区保护并处理保留类型。管理动态 Idle 表的增删与轮询，静态模式下读取应用定义的 Idle 表。 |
| [环形缓冲区](../include/queue_ringbuf.c) | 直接使用编译期容量 `MAX_EVENTS`。尾插推进 `tail`，出队推进 `head`，前插先将 `head` 回退一格再写入。三种操作均用 `MAX_EVENTS - 1` 作回绕掩码。队满时拒绝两种插入并保留原有顺序。 |
| [订阅管理](../core/subscriber.c) | 动态模式下追加订阅，按组 ID 删除时原地压缩并保留注册顺序。静态模式下提供应用定义的订阅表和编译期槽数。 |
| [分发器](../core/dispatcher.c) | 按所选模式遍历订阅表，匹配事件类型并调用非空回调。分发和业务回调均在队列临界区之外运行。 |
| [Cortex-M3 Port](../port/cortex_m3/porting.h) | 通过 STM32F1 的 CMSIS 接口保存并恢复 `PRIMASK`。每次进入临界区都返回本次调用的原状态，由对应的退出操作恢复，支持嵌套。 |
| [经典 AVR Port](../port/AVR/porting.h) | 进入临界区时保存 `SREG` 并调用 `cli()`，退出时恢复原值。在普通 ISR 中发布事件后仍保持关中断状态。 |
| [静态配置](../config.h) | 配置事件队列容量和两张表的槽数，并独立选择订阅表、Idle 表的模式。 |
| [单头文件生成器](../tools/generate_single_header.py) | 合并公开 API、实现和选定的 Port，根据 `framework.h` 中的声明识别公开函数。 |

## 单头文件构建

在仓库根目录执行生成命令，每次选择一个平台。

| 命令 | 产物 | 设备头文件 |
| --- | --- | --- |
| `python tools/generate_single_header.py -arm`（默认） | [micro_event.h](../micro_event.h) | STM32F1 SPL 和 CMSIS |
| `python tools/generate_single_header.py -avr` | [micro_event_avr.h](../micro_event_avr.h) | AVR-LibC |

用 `--output PATH` 指定输出位置。追加 `--check` 可对照当前源码检查指定产物，不写文件。修改共享代码后应分别重新生成两份头文件。

在且仅在一个 C 文件中先定义 `MICRO_EVENT_IMPLEMENTATION` 再包含所选头文件，其余文件直接包含。单独提供 [config.h](../config.h)，同一目标中的配置应保持一致。使用单头文件时，构建目标中不再加入多文件实现。公开函数保留外部链接，内部函数声明为 `static inline`，由编译器决定是否内联。

## 使用约定

### 容量、事件编号与返回值

| 配置项 | 当前默认值 | 单位 |
| --- | ---: | --- |
| `MAX_EVENTS` | 8 | 同时等待处理的完整事件数 |
| `MAX_SUBSCRIBERS` | 8 | 订阅槽数，同一事件类型可占用多个槽 |
| `MAX_IDLE_EVENTS` | 8 | 常驻 Idle 回调槽数 |

- **队列容量取 1～128 之间的 2 的幂。** 队列在事件槽之外仅保留 `head`、`tail` 和 `count` 三个 `uint8_t` 字段。去掉 `size` 后，ATtiny13A 的队列节省 1 B，其他平台的实际节省量受对齐影响。订阅表和 Idle 表的容量各取 1～255。
- **业务事件编号取 11～254，255 保留。** 0～10 属于 `core/event.h` 中的 `eventType_t`，其中 `RINGBUF_EMPTY`（5）是队空标记。发布 `RINGBUF_EMPTY` 会返回 `EVENT_ERR`。业务类型应避开框架状态值。
- **检查返回对象的 `event_type`。** 两种发布方式入队成功均返回 `EVT_OK`，队满返回 `RINGBUF_FULL`。`RINGBUF_EMPTY` 专供出队表示队空，传给 `Event_publish()` 或 `Event_pushfront()` 会返回 `EVENT_ERR`。动态订阅表或 Idle 表注册满时，分别返回 `SUBSCRIBER_POOL_FULL` 或 `IDLE_QUEUE_FULL`。调用方当场处理失败，队列故障的报告无需再次入队。

### 静态订阅表与 Idle 表

在 `config.h` 中独立开启下列选项，并让应用和框架的各个源文件使用同一份配置。
每张启用的表由应用在一个 C 源文件中定义一次，使用表中所列的限定符和外部链接。多文件构建
包含 `framework.h`，单头文件构建包含目标平台对应的头文件。

静态表的限定符展开为 `PLATFORM_CONST`。AVR GCC 同时定义 `__AVR__` 和 `__FLASH` 时，默认使用 `const __flash`，其他情况下默认使用 `const`。动态表的只读访问使用普通 `const`。应用中的表定义应与下方声明一致。

| 选项 | 应用定义 | 静态模式下不可用的接口 |
| --- | --- | --- |
| `USE_CONST_SUB_POOL` | `PLATFORM_CONST_SUB subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS]` | `Subscriber_publish()`、`Subscriber_logout()` |
| `USE_CONST_IDLE_POOL` | `PLATFORM_CONST_IDLE IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS]` | `Framework_idle_add()`、`Framework_idle_del()` |

动态表的配置值是容量上限，分发或轮询使用当前已注册的槽数。静态订阅表每次分发依次
检查 `MAX_SUBSCRIBERS` 个槽，空回调会被跳过。静态 Idle 表每个空闲步检查一个槽，
并按 `MAX_IDLE_EVENTS` 回绕。空槽也会推进游标。没有 Idle 回调时，可以将
`MAX_IDLE_EVENTS` 设为 1，再用 `{NULL}` 初始化对应的表。订阅的 `priv` 仍用于传递
回调上下文，可以指向应用管理的可写对象。 [完整配置与代码示例](../README.md#静态订阅表与-idle-表)

### 动态订阅与 Idle Hook 的增删

| 接口 | 行为 |
| --- | --- |
| `Subscriber_publish(type, handler, context, id)` | 追加一条订阅。调用者指定 `uint8_t id` 作为组 ID。不同事件或回调可以共用同一个组 ID。分发按事件类型匹配。 |
| `Subscriber_logout(id)` | 删除所有组 ID 匹配的订阅，返回删除数量。没有匹配项时返回 `0`。 |
| `Framework_idle_add(fn)` | 将回调追加到 Idle 表，轮询按注册顺序进行。传入 `NULL` 返回 `NULL_PTR_ERR`。 |
| `Framework_idle_del(fn)` | 按函数指针删除所有匹配的 Idle 槽，以 `uint8_t` 返回删除数量。没有匹配项时返回 `0`。 |

两张动态表都使用紧凑数组。注册追加到表尾，删除时扫描并原地压缩一次，保留剩余条目的相对注册顺序。Idle 删除后，从旧游标指向的位置起，按原轮询顺序找到第一个仍在表中的回调继续。回调在分发过程中请求删除时，匹配的槽先标记为失效，本次分发不再调用它们，等分发返回后再压缩表。

注册成功时返回对象的 `priv` 指向当时的订阅槽。注销可能移动剩余订阅，调用注销后应丢弃此前保存的槽位指针。需要注销时保存应用选定的组 ID。

### 回调与载荷生命周期

回调签名为 `void handler(const event_t *evt, void *context)`。`evt->priv` 指向本次事件的载荷，`context` 来自 `subscriber_t.priv`，由动态注册或静态表初始化提供。多个订阅者可以复用同一个回调，并各自传入自己的设备实例。回调中的 `evt` 指针仅在本次调用期间有效。注册上下文指向的对象应在使用它的回调期间保持有效。

v0.2.0 移除了 `subscriber_t.last_payload`。此前通过订阅句柄轮询载荷的应用，可以注册一个回调，把需要保留的值从 `evt->priv` 复制到 `context` 指向的应用状态，之后再从该状态读取。

队列复制事件结构体，结构体中的载荷指针指向发布方管理的对象。发布时允许载荷为 `NULL`。有载荷时，对象应至少存活到所有使用它的回调完成读取。如果应用要在回调结束后继续使用同一载荷对象，发布方应保证它存活到最后一次读取。发布函数中的局部变量离开作用域后地址即失效。若 ISR 在分发前复用同一块缓冲区，订阅者读到的是复用后的内容。

### 并发和低功耗

- 每次启动调用一次 `Framework_init()`。动态订阅与 Idle Hook 的增删在主循环中执行，例如在两次 `Framework_Step()` 之间或回调内调用。分发过程中新增的订阅从之后的事件开始生效，删除则在本次分发返回后生效。ISR 可以抢占主循环，并通过 `Event_publish()` 或 `Event_pushfront()` 入队。动态订阅表和 Idle 表的更新与事件队列使用同一套临界区。分发器读取一次槽数，并只用 `i < count` 的索引访问订阅表。STM32F1 保存 `PRIMASK`，AVR 保存 `SREG`。各层临界区退出时恢复本层保存的状态。
- 订阅回调和 Idle Hook 返回后，主循环才能处理下一个事件。耗时工作会延后后续分发，ISR 发布者仍可能继续填充队列。
- 需要在 Idle Hook 中休眠时调用 `Framework_sleep()`。它只在事件队列为空时进入 Port 的休眠，判空和休眠期间保持关中断。判空之后到来的中断会唤醒 CPU，并在恢复中断后进入处理函数，新事件不会留在队列里等待。STM32F1 Port 启用 `SYS_1MS_WAKEUP` 时，`Framework_init()` 会配置 SysTick，应用需要提供 `SysTick_Handler()`。应用接管 SysTick 时可在 `config.h` 关闭该选项。
- AVR 的休眠模式和唤醒源由应用配置。AVR 上保持 `SYS_1MS_WAKEUP` 未定义，开启后会在编译时报错。`Port_Sleep()` 按 `set_sleep_mode()` 选定的模式执行一次休眠指令。[ATtiny13A 示例](../test/benchmark/ATtiny13a-memory/main.c) 使用 Timer0 比较匹配 A 中断发布事件。

## STM32F103ZE 响应延迟

在 72 MHz 下使用 Arm Compiler 6.16、`-O3` 和 LTO，关闭 SysTick。静态表版（8 个事件槽、1 个订阅者、1 个空 Idle 表项）平均 **82.500 周期（1.146 µs）**，裸机标志位轮询平均 **38.505 周期（0.535 µs）**。两版各测 1,000 次，从 ISR 内发布事件或置位前计时至 GPIO 写入后，平均差值 **43.995 周期** 包含主循环等待。相同表配置的 AC5 版平均为 286.130 周期。[AC6 配置与实测数据](../test/benchmark/isr-to-gpio-latency/isr-to-gpio-latency.md#ac6-关闭-systick-后的静态表与裸机轮询对比)

### v0.3.0 AC5 基线

在 STM32F103ZE、72 MHz、ARMCC 5 的单订阅者台架中，多文件 `-O2` 基线平均为 **449.778 周期**，`all_static_inline` 发行构建平均为 **274.250 周期（3.809 µs）**，累计降低 **39.03%**。裸机标志位轮询平均为 **74.000 周期（1.028 µs）**。这是 ISR 发布或置标志位到 GPIO 写入的端到端延迟，包含主循环等待，采样分布对 TIM2 中断相对于队列检查的进入时机较为敏感。 [基准报告与原始样本 CSV](../test/benchmark/isr-to-gpio-latency/isr-to-gpio-latency.md)

将[框架版](../test/benchmark/isr-to-gpio-latency/testbench/tb_benchmark.c)和[裸机版](../test/benchmark/isr-to-gpio-latency/testbench/tb_without_framework.c)分别作为台架工程的入口构建。
框架版启用 `SYS_1MS_WAKEUP` 时使用板级 `SysTick_Handler()`，裸机版在自己的入口文件内提供该处理函数。

[RFC](rfc/RCF%5Bbefore%20v0.3.0%5D.md) 中的单项发布与分发周期、v0.2.2 和 v0.3.0 的同配置 RAM / Flash 对比，以及积压时的前插延迟留待后续基准覆盖。

## ATtiny13A 内存占用

AVR GCC 7.3.0 编译的完整示例占 **556 B Flash** 和 **16 B 常驻 SRAM**。4 个事件各 3 B，加上 3 个队列字段和 1 个 Idle 游标，共 16 B。LTO 将 4 条静态订阅展开为代码，两个 Idle 指针保留在 Flash 中。计入 Timer0 打断回调的情况，估算栈峰值为 22 B，剩余 26 B SRAM。[编译命令、MAP 与栈分析](../test/benchmark/ATtiny13a-memory/memory-usage.md)

## STM32F103ZE 内存占用（v0.3.2）

在 STM32F103ZE 上用 ARMCC 5 编译，事件队列、订阅表和 Idle 表各为 8 槽时，
两张表改为静态后，框架常驻 RAM 从 **199 B** 降到 **69 B**，节省 **130 B（65.33%）**。
动态版的 130 B 来自订阅表 96 B、Idle 表 32 B 和两个 1 B 计数。
静态版保留 68 B 事件队列和 1 B Idle 读取游标，两张表合计占 128 B Flash。

事件队列保持 8 槽时，静态订阅表和 Idle 表各从 8 槽缩至 1 槽，框架常驻 RAM
仍为 **69 B**，表本体的 Flash 从 128 B 降至 16 B。框架常驻 RAM 按框架数据符号统计，
测试台架的采样数组和预留栈计入整机 RAM。 [内存占用报告与三份链接 map](../test/benchmark/stm32f103-memory/memory-usage.md)

## 未实现项与设计范围

- **热重初始化。** `Framework_init()` 用于启动阶段，每次启动调用一次。
- **平台移植与板级休眠。** 仓库为 STM32F1（Cortex-M3）和经典 AVR 提供临界区实现。Cortex-M0 等其他目标需要对应的 Port；开发板的唤醒源、休眠指令及功耗配置由应用提供。
- **调度与定时。** 按项目设计，框架采用协作式主循环，共享调用栈，使用静态存储。抢占式任务调度、独立任务栈、动态内存分配和软件定时器均在框架职责之外。

## 补充

- **启动顺序与注册。** 调用一次 `Framework_init()`，完成所需的动态注册并检查返回值，再启用会发布事件的中断源。动态表的后续增删由主循环在单步调用之间执行。重复注册会占用多个槽，同一个回调可能执行多次。 [框架初始化](../core/framework.c#L10) · [订阅注册](../core/framework.c#L39)

- **发布与消费。** 应用、回调和普通可屏蔽 ISR 可以通过 `Event_publish()` 或 `Event_pushfront()` 入队。由同一执行上下文运行 `Framework_loop()` 或调用 `Framework_Step()`。应用和 ISR 应避免直接调用 `Queue_pop()`、`dispatcher()` 或全局队列底层的 `ringbuf_*()`，以免取走待分发事件、递归分发或绕过临界区。在 Cortex-M3 上，NMI 与 HardFault 不在 `PRIMASK` 的保护范围内。临界区进入与退出应成对使用，并恢复各次调用自己的保存值。 [队列访问](../core/queue.c#L26) · [单步处理](../core/framework.c#L25) · [临界区](../port/cortex_m3/porting.h#L4)

- **返回值与过载。** `EVT_OK` 表示事件已入队。无匹配订阅者时，事件正常消费后结束。`RINGBUF_FULL` 表示拒绝新事件，保留已有队列内容及顺序。发布方负责决定丢弃、记录或稍后重试。ISR 和主循环回调里都应避免循环重试等空位，因为释放空位依赖主循环继续出队。 [发布接口](../core/framework.h#L11) · [队满处理](../include/queue_ringbuf.c#L21)

- **事件载荷与上下文。** 为每个业务类型约定载荷类型、对齐和是否允许 `NULL`。入队复制 `event_t`，载荷指针引用发布方的缓冲区，发布方要保证缓冲区在所有读取完成前有效，并协调 ISR 或 DMA 的复用时机。回调里的 evt 地址只在本次调用期间有效。注册 context 指向的对象应覆盖其使用期间。同一事件的多个订阅者共享载荷，默认按只读使用，确需修改时要事先约定读写顺序。 [事件结构](../core/event.h#L23) · [队列复制](../include/queue_ringbuf.c#L26) · [分发实现](../core/dispatcher.c#L7)

- **空回调。** `handler == NULL` 的订阅仍占用一个槽，分发时跳过该槽。应用若跨 ISR 共享自己保存的载荷状态，应负责同步访问。 [订阅注册](../core/subscriber.c#L38) · [分发实现](../core/dispatcher.c#L9)

- **回调时长与休眠。** 订阅回调和 Idle Hook 都应尽快返回，尤其不能等待由同一个主循环将来分发的事件。队列持续非空时，Idle Hook 可能一直得不到执行，周期任务应由独立时基驱动。ISR 若在判空后、`WFI` 前完成入队，事件会留在队列里等待下一次有效唤醒。依赖 SysTick 兜底时，要在实际板卡和目标休眠模式下验证它确实能唤醒。 [框架初始化](../core/framework.c#L10) · [并发和低功耗](#并发和低功耗)
