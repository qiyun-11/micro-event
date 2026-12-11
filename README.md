# Minimal Event Bus

[中文](#中文)

I posted this shit on github.  
That line came to me after watching face-hh’s YouTube livestream and getting a reply from him on the absolutely unhinged issue I’d opened.

## v0.3.0

This release focuses on ISR-to-GPIO latency. On an STM32F103ZE at 72 MHz with ARMCC 5, the `all_static_inline` build averaged **274.250 cycles (3.809 µs)**, down **39.03%** from the multi-file `-O2` baseline of 449.778 cycles. Bare-metal flag polling averaged **74.000 cycles (1.028 µs)**. These measurements cover the full path from the ISR's publish or flag operation to the GPIO write. [Benchmark results](test/benchmark/isr-to-gpio-latency/isr-to-gpio-latency.md)

- The STM32F1 release uses the generated [single header](micro_event.h). The generator keeps the functions declared in `framework.h` public and emits internal functions as `static inline`.
- `Event_pushfront(type, priv)` puts an event at the head of the queue for the next dispatch. The current callback runs to completion, and a full queue returns `RINGBUF_FULL`.
- `Framework_idle_del(fn)` returns the number of hooks removed as a `uint8_t`.

## Get the shit running

**Run the regression suite on Windows.** Add CMake, MinGW GCC, and `mingw32-make` to your `PATH`. Open PowerShell in the project root and run:

```powershell
.\build_test.bat
.\build\test_v0.2.2.exe
```

The executable runs all 11 regression cases. To run one case, use `.\build\test_v0.2.2.exe test_pushfront`. [Test source](test/test_v0.2.2.c)

**Integrate the STM32F1 single header.** Add `micro_event.h`, `config.h`, and the STM32F1 device headers to your include path. In one C source file, define the implementation macro before including the header.

```c
#define MICRO_EVENT_IMPLEMENTATION
#include "micro_event.h"
```

Other source files can include `micro_event.h` directly. This target compiles the implementation above together with the application and its board support. Set up the device macro and startup code as usual. The default `config.h` enables `SYS_1MS_WAKEUP`, which requires an application `SysTick_Handler()`. Disable that option if the application manages SysTick.

For a multi-file build, compile the `.c` files from `core/`, `include/`, and the target port. Add the project root and those directories to your include path, then include `framework.h`. With either build, call `Framework_init()` once, register subscribers, and run `Framework_loop()` or call `Framework_Step()` from your main loop. Ordinary maskable ISRs can publish through `Event_publish()` or `Event_pushfront()`. [Architecture](docs/architecture_en.md)

## What is this?

A minimal bare-metal event framework for resource-constrained MCUs. It adds asynchronous event handling to a traditional super loop with minimal RAM, flash, and runtime overhead.

## How it works

- **Event Queue** holds events waiting to be processed.
- **Subscriber Table** holds registered subscribers separately from the event queue.
- **`IDLE_POOL`** holds registered idle callbacks separately from the event system.

The framework uses a global ring buffer as its event queue. The dispatcher takes events from the queue, finds matching subscribers in the subscriber table, and runs their callbacks.

When the event queue is empty, the main loop runs one registered idle hook per step, advancing in registration order. Idle hooks can handle lightweight background work or put the CPU to sleep.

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

### v0.3.0

本版的重点是优化从中断发布事件到 GPIO 翻转的延迟。在 STM32F103ZE、72 MHz 和 ARMCC 5 的台架上，`all_static_inline` 版的平均延迟为 **274.250 周期（3.809 µs）**，比多文件 `-O2` 基线的 449.778 周期低 **39.03%**。裸机标志位轮询平均为 **74.000 周期（1.028 µs）**。测量覆盖从 ISR 发布事件或设置标志位到 GPIO 写入的完整路径。 [基准报告](test/benchmark/isr-to-gpio-latency/isr-to-gpio-latency.md)

- STM32F1 发行版使用工具生成的[单头文件](micro_event.h)。生成器保留 `framework.h` 声明的公开函数，其余内部函数声明为 `static inline`。
- `Event_pushfront(type, priv)` 将事件插入队头，优先在下次出队时处理。当前回调会执行完毕，队满时返回 `RINGBUF_FULL`。
- `Framework_idle_del(fn)` 用 `uint8_t` 返回删除的回调数量。

### Get the shit running

**在 Windows 上运行回归测试。** 将 CMake、MinGW GCC 和 `mingw32-make` 加入 `PATH`，在项目根目录用 PowerShell 运行。

```powershell
.\build_test.bat
.\build\test_v0.2.2.exe
```

程序会运行 11 项测试并汇总结果。单跑前插用例时，执行 `.\build\test_v0.2.2.exe test_pushfront`。 [测试源码](test/test_v0.2.2.c)

**接入 STM32F1 单头文件。** 将 `micro_event.h`、`config.h` 和 STM32F1 设备头文件放入头文件搜索路径，并在一个 C 源文件中先定义实现宏。

```c
#define MICRO_EVENT_IMPLEMENTATION
#include "micro_event.h"
```

其他源文件可以直接包含 `micro_event.h`。该构建目标使用上述实现单元、应用源码和板级支持文件。按台架要求配置设备宏和启动文件。默认 `config.h` 启用了 `SYS_1MS_WAKEUP`，应用需提供 `SysTick_Handler()`。应用接管 SysTick 时可关闭该选项。

多文件构建则将 `core/`、`include/` 和目标 Port 目录下的 `.c` 文件加入工程，把项目根目录和这几个目录加入头文件搜索路径，再包含 `framework.h`。两种构建都在启动时调用一次 `Framework_init()`，注册订阅者，再进入 `Framework_loop()`，也可以在自己的主循环里调用 `Framework_Step()`。普通可屏蔽中断可用 `Event_publish()` 或 `Event_pushfront()`。 [架构文档](docs/architecture.md)

### 这是什么项目？
- 面向资源受限 MCU 的极简裸机事件驱动框架，旨在以极低的 RAM、Flash 和运行时开销，为传统 Super Loop 提供异步事件处理能力。

### 基本原理
Event Queue：存放待处理的事件。
Subscribe Table：存放长期注册的订阅者，不进入事件队列。
IDLE_POOL：存放长期注册的空闲回调，独立于事件系统。

- 框架采用全局 Ring Buffer 作为事件队列。

- Dispatcher 从队列中取出 Event，通过 Subscriber Table 查找对应的订阅者，并执行其回调函数。

- 框架用独立的 `IDLE_POOL` 存放常驻空闲回调。事件队列为空时，每次单步按注册顺序运行一个回调，用于后台处理或休眠。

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

