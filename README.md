# Minimal Event Bus

[中文](#中文)

I posted this shit on github.  
That line came to me after watching face-hh’s YouTube livestream and getting a reply from him on the absolutely unhinged issue I’d opened.

### v0.3.2 Static subscriber and Idle tables

Enable either option independently in `config.h`. A static table uses every
configured slot in array order. Set the slot count to match the table. The
following settings configure one subscriber and one Idle hook.

```c
#define USE_CONST_SUB_POOL
#define USE_CONST_IDLE_POOL
#define MAX_SUBSCRIBERS 1
#define MAX_IDLE_EVENTS 1
```

Define the selected tables once in an application C file. Give them external
linkage by using `const` without `static`. Use the same `config.h` for all
framework and application files.

```c
#include <stddef.h>
#include "micro_event.h"  /* Use "framework.h" in a multi-file build. */

static void on_event(const event_t *evt, void *context)
{
    (void)evt;
    (void)context;
}

static void on_idle(void)
{
}

const subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS] = {
    {.subscribe_evt = NORMAL_EVT_0, .handler = on_event, .priv = NULL, .id = 0},
};

const IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS] = {on_idle};
```

In this example, call `Framework_init()` once and run `Framework_Step()` from the
main loop or enter `Framework_loop()`. With `USE_CONST_SUB_POOL` enabled,
`Subscriber_publish()` and `Subscriber_logout()` are unavailable. With
`USE_CONST_IDLE_POOL` enabled, `Framework_idle_add()` and `Framework_idle_del()`
are unavailable. To use static Idle mode without a callback, keep
`MAX_IDLE_EVENTS` at 1 and initialize the table with `{NULL}`. The framework
skips null callbacks.

With 8 event slots, 8 subscriber slots, and 8 Idle slots on the STM32F103ZE,
enabling both static tables reduced **framework RAM from 199 B to 69 B**,
saving **130 B (65.33%)**. The two tables occupy 128 B of Flash.
[STM32F103ZE RAM and Flash measurements](test/benchmark/stm32f103-memory/memory-usage.md)

## v0.3.0

This release focuses on ISR-to-GPIO latency. On an STM32F103ZE at 72 MHz with ARMCC 5, the `all_static_inline` build averaged **274.250 cycles (3.809 µs)**, down **39.03%** from the multi-file `-O2` baseline of 449.778 cycles. Bare-metal flag polling averaged **74.000 cycles (1.028 µs)**. These measurements cover the full path from the ISR's publish or flag operation to the GPIO write. [Benchmark results](test/benchmark/isr-to-gpio-latency/isr-to-gpio-latency.md)

- The STM32F1 release uses the generated [single header](micro_event.h). The generator keeps the functions declared in `framework.h` public and emits internal functions as `static inline`.
- `Event_pushfront(type, priv)` puts an event at the head of the queue for the next dispatch. The current callback runs to completion, and a full queue returns `RINGBUF_FULL`.
- `Framework_idle_del(fn)` returns the number of hooks removed as a `uint8_t`.

## Get the shit running

**Run the regression suite on Windows.** Add CMake, MinGW GCC, and `mingw32-make` to your `PATH`. Open PowerShell in the project root and run:

```powershell
.\build_test.bat
.\build\test_v0.3.0.exe
.\build\test_static_pool.exe
```

The executable runs all 11 regression cases. To run one case, use `.\build\test_v0.3.0.exe test_pushfront`. `test_static_pool.exe` uses its own configuration and checks static subscriber dispatch and idle polling. Keep the project `config.h` in dynamic mode when building both test targets. [Test source](test/test_v0.3.0.c) · [Static pool test](test/test_static_pool.c)

**Integrate the STM32F1 single header.** Add `micro_event.h`, `config.h`, and the STM32F1 device headers to your include path. In one C source file, define the implementation macro before including the header.

```c
#define MICRO_EVENT_IMPLEMENTATION
#include "micro_event.h"
```

Other source files can include `micro_event.h` directly. This target compiles the implementation above together with the application and its board support. Set up the device macro and startup code as usual. If you enable `SYS_1MS_WAKEUP` in `config.h`, provide an application `SysTick_Handler()`. Leave it disabled if the application configures SysTick itself.

For a multi-file build, compile the `.c` files from `core/`, `include/`, and the target port. Add the project root and those directories to your include path, then include `framework.h`. With either build, call `Framework_init()` once. In dynamic mode, register subscribers before running `Framework_loop()` or calling `Framework_Step()` from your main loop. Ordinary maskable ISRs can publish through `Event_publish()` or `Event_pushfront()`. [Architecture](docs/architecture_en.md)

## What is this?

A minimal bare-metal event framework for resource-constrained MCUs. It adds asynchronous event handling to a traditional super loop with minimal RAM, flash, and runtime overhead.

## How it works

- **Event Queue** holds events waiting to be processed.
- **Subscriber Table** holds registered subscribers separately from the event queue.
- **`IDLE_POOL`** holds registered idle callbacks separately from the event system.

The framework uses a global ring buffer as its event queue. The dispatcher takes events from the queue, finds matching subscribers in the subscriber table, and runs their callbacks.

When the event queue is empty, the main loop checks one idle slot per step. It follows registration order for a dynamic table and array order for a static table. Idle hooks can handle lightweight background work or put the CPU to sleep.

## API stability

The public API may change before v1.0.0. Internal APIs may change in any release.

## Design principles

- **No dynamic allocation.** All framework resources are statically allocated.
- **No preemption.** All handlers share the main loop’s call stack.
- **No mandatory hardware resources.** The framework requires no dedicated hardware timer or other peripheral.
- **No software timers.** Timing is handled by the application.
- **Interrupt-driven wakeup.** Hardware interrupts wake the CPU from sleep. SysTick can serve as an optional periodic wakeup source.
- **Minimalism.** Keep the architecture simple and add complexity only when there’s a demonstrated performance need.

**Design philosophy**

- Aim to preserve public API compatibility from v1.0.0 onward.
- Keep it minimal.

Just for fun.


---

## 中文

I posted this shit on github.
这句话并不是空穴来风，而是刚刚在油管看了face-hh老哥的直播，再加上他刚刚回了我极其抽象的issue有感而发

#### v0.3.2 静态订阅表与 Idle 表

在 `config.h` 中可以独立开启下面两个选项。静态表按数组下标顺序访问配置的每个槽，
槽数应与应用定义的表匹配。下面配置一个订阅者和一个 Idle 回调。

```c
#define USE_CONST_SUB_POOL
#define USE_CONST_IDLE_POOL
#define MAX_SUBSCRIBERS 1
#define MAX_IDLE_EVENTS 1
```

在应用的一个 C 源文件中定义所选的表。定义要带 `const`，使用外部链接，所以省略 `static`。
应用和框架的所有源文件使用同一份 `config.h`。

```c
#include <stddef.h>
#include "micro_event.h"  /* 多文件构建使用 "framework.h"。 */

static void on_event(const event_t *evt, void *context)
{
    (void)evt;
    (void)context;
}

static void on_idle(void)
{
}

const subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS] = {
    {.subscribe_evt = NORMAL_EVT_0, .handler = on_event, .priv = NULL, .id = 0},
};

const IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS] = {on_idle};
```

这个例子在启动时调用一次 `Framework_init()`，随后在主循环里调用 `Framework_Step()`，
或直接进入 `Framework_loop()`。开启 `USE_CONST_SUB_POOL` 后，
`Subscriber_publish()` 和 `Subscriber_logout()` 不可用。开启 `USE_CONST_IDLE_POOL` 后，
`Framework_idle_add()` 和 `Framework_idle_del()` 不可用。如果使用静态 Idle 模式但没有回调，
将 `MAX_IDLE_EVENTS` 设为 1，并用 `{NULL}` 初始化 Idle 表。框架会跳过空回调。

在 STM32F103ZE 上，事件队列、订阅表和 Idle 表各为 8 槽时，开启两张静态表使
**框架常驻 RAM 从 199 B 降到 69 B**，节省 **130 B（65.33%）**。两张表占用 128 B Flash。
[STM32F103ZE RAM 和 Flash 实测](test/benchmark/stm32f103-memory/memory-usage.md)

### v0.3.0

本版的重点是优化从中断发布事件到 GPIO 翻转的延迟。在 STM32F103ZE、72 MHz 和 ARMCC 5 的台架上，`all_static_inline` 版的平均延迟为 **274.250 周期（3.809 µs）**，比多文件 `-O2` 基线的 449.778 周期低 **39.03%**。裸机标志位轮询平均为 **74.000 周期（1.028 µs）**。测量覆盖从 ISR 发布事件或设置标志位到 GPIO 写入的完整路径。 [基准报告](test/benchmark/isr-to-gpio-latency/isr-to-gpio-latency.md)

- STM32F1 发行版使用工具生成的[单头文件](micro_event.h)。生成器保留 `framework.h` 声明的公开函数，其余内部函数声明为 `static inline`。
- `Event_pushfront(type, priv)` 将事件插入队头，优先在下次出队时处理。当前回调会执行完毕，队满时返回 `RINGBUF_FULL`。
- `Framework_idle_del(fn)` 用 `uint8_t` 返回删除的回调数量。

### Get the shit running

**在 Windows 上运行回归测试。** 将 CMake、MinGW GCC 和 `mingw32-make` 加入 `PATH`，在项目根目录用 PowerShell 运行。

```powershell
.\build_test.bat
.\build\test_v0.3.0.exe
.\build\test_static_pool.exe
```

程序会运行 11 项测试并汇总结果。单跑前插用例时，执行 `.\build\test_v0.3.0.exe test_pushfront`。 `test_static_pool.exe` 使用独立配置，验证静态订阅分发和 Idle 轮询。一起构建两个测试目标时，项目的 `config.h` 使用动态模式。 [测试源码](test/test_v0.3.0.c) · [静态表测试](test/test_static_pool.c)

**接入 STM32F1 单头文件。** 将 `micro_event.h`、`config.h` 和 STM32F1 设备头文件放入头文件搜索路径，并在一个 C 源文件中先定义实现宏。

```c
#define MICRO_EVENT_IMPLEMENTATION
#include "micro_event.h"
```

其他源文件可以直接包含 `micro_event.h`。该构建目标使用上述实现单元、应用源码和板级支持文件。按台架要求配置设备宏和启动文件。在 `config.h` 开启 `SYS_1MS_WAKEUP` 时，应用需提供 `SysTick_Handler()`。如果应用自行配置 SysTick，保持该选项关闭。

多文件构建则将 `core/`、`include/` 和目标 Port 目录下的 `.c` 文件加入工程，把项目根目录和这几个目录加入头文件搜索路径，再包含 `framework.h`。两种构建都在启动时调用一次 `Framework_init()`。动态模式下先注册订阅者，再进入 `Framework_loop()`，也可以在自己的主循环里调用 `Framework_Step()`。普通可屏蔽中断可用 `Event_publish()` 或 `Event_pushfront()`。 [架构文档](docs/architecture.md)

### 这是什么项目？
- 面向资源受限 MCU 的极简裸机事件驱动框架，旨在以极低的 RAM、Flash 和运行时开销，为传统 Super Loop 提供异步事件处理能力。

### 基本原理
Event Queue：存放待处理的事件。
Subscribe Table：存放长期注册的订阅者，不进入事件队列。
IDLE_POOL：存放长期注册的空闲回调，独立于事件系统。

- 框架采用全局 Ring Buffer 作为事件队列。

- Dispatcher 从队列中取出 Event，通过 Subscriber Table 查找对应的订阅者，并执行其回调函数。

- 框架用独立的 `IDLE_POOL` 存放常驻空闲回调。事件队列为空时，每次单步检查一个 Idle 槽。动态表按注册顺序轮询，静态表按数组顺序轮询，回调可用于后台处理或休眠。

### API 稳定性

在 v1.0.0 发布前，项目不承诺外部 API 的稳定性，升级时可能需要调整调用代码。内核 API 属于内部实现，任何版本都不承诺其稳定性。

### 设计原则
- No Dynamic Allocation：不使用动态内存分配，所有框架资源静态分配。

- No Preemption：不提供抢占式调度，不分配独立任务栈，所有 Handler 共享主循环调用栈。

- No Mandatory Hardware Resources：不强制占用任何硬件定时器或其他外设。

- No Software Timer：框架不提供软件定时器，时间管理交给应用层。

- Interrupt-driven Wakeup：CPU 休眠后的唤醒依赖硬件中断。可以选择使用 SysTick 提供周期性兜底唤醒，但不强制要求。

- Minimalism：优先保持架构简单，不为未经验证的性能需求引入额外复杂度

- Design Philosophy
- Aim to preserve public API compatibility from v1.0.0 onward.
- Keep it minimal.

- Just for fun.

