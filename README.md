Minimal Event Bus
**中文翻译在下面**

I posted this shit on github.  
That line came to me after watching face-hh’s YouTube livestream and getting a reply from him on the absolutely unhinged issue I’d opened.

## Get the shit running

**Run the example on Windows.** Add CMake, MinGW GCC, and `mingw32-make` to your `PATH`. Open PowerShell in the project root and run:

```powershell
.\build_test.bat
.\build\test_v0.2.2.exe
```

The [example](test_v0.1/test.c) prints temperature, humidity, and light readings, then prints `IDLE` once a second. Press `Ctrl+C` to exit.

**Integrate it into a bare-metal project.** Add the `.c` files from `core/`, `include/`, and the port directory for your target platform. Add the project root and those directories to your include path. Include `framework.h`, call `Framework_init()` once at startup, register callbacks with `Subscriber_publish()`, then enter `Framework_loop()`. Application code and maskable interrupt handlers can publish events with `Event_publish()`.

## What is this?

A minimal bare-metal event framework for resource-constrained MCUs. It adds asynchronous event handling to a traditional super loop with minimal RAM, flash, and runtime overhead.

## How it works

- **Event Queue** holds events waiting to be processed.
- **Subscriber Table** holds registered subscribers separately from the event queue.
- **`IDLE_POOL`** holds registered idle callbacks separately from the event system.

The framework uses a global ring buffer as its event queue. The dispatcher takes events from the queue, finds matching subscribers in the subscriber table, and runs their callbacks.

When the event queue is empty, the main loop runs callbacks from `IDLE_POOL` in order. These callbacks can handle lightweight background work or put the CPU to sleep.

## Design principles

- **No dynamic allocation.** All framework resources are statically allocated.
- **No preemption.** All handlers share the main loop’s call stack.
- **No mandatory hardware resources.** The framework requires no dedicated hardware timer or other peripheral.
- **No software timers.** Timing is handled by the application.
- **Interrupt-driven wakeup.** Hardware interrupts wake the CPU from sleep. SysTick can serve as an optional periodic wakeup source.
- **Minimalism.** Keep the architecture simple and add complexity only when there’s a demonstrated performance need.

**Design philosophy**

- Never break userspace.
- Keep it minimal.

Just for fun.


#########################################################################################################################################


Minimal Event Bus

I posted this shit on github.
这句话并不是空穴来风，而是刚刚在油管看了face-hh老哥的直播，再加上他刚刚回了我极其抽象的issue有感而发

## Get the shit running

**在 Windows 上运行示例。** 将 CMake、MinGW GCC 和 `mingw32-make` 加入 `PATH`，然后在项目根目录用 PowerShell 运行：

```powershell
.\build_test.bat
.\build\test_v0.1.exe
```

[示例](test_v0.1/test.c) 会打印温度、湿度和光照读数，随后每秒打印一次 `IDLE`。按 `Ctrl+C` 退出。

**接入裸机工程。** 将 `core/`、`include/` 和目标平台 Port 目录下的 `.c` 文件加入工程，并将项目根目录及这几个目录加入头文件搜索路径。包含 `framework.h` 后，在启动时调用一次 `Framework_init()`，用 `Subscriber_publish()` 注册回调，再进入 `Framework_loop()`。应用或可屏蔽中断可用 `Event_pub

I posted this shit on github.
这句话并不是空穴来风，而是刚刚在油管看了face-hh老哥的直播，再加上他刚刚回了我极其抽象的issue有感而发

## Get the shit running

**在 Windows 上运行示例。** 将 CMake、MinGW GCC 和 `mingw32-make` 加入 `PATH`，然后在项目根目录用 PowerShell 运行：

```powershell
.\build_test.bat
.\build\test_v0.2.2.exe
```

[示例](test/test.c) 会打印温度、湿度和光照读数，随后每秒打印一次 `IDLE`。按 `Ctrl+C` 退出。

**运行回归测试。** 构建后，在项目根目录运行 `.\build\test_v0.2.2.exe`，程序会运行全套测试并汇总结果。只跑队列满用例时，运行 `.\build\test_v0.2.2.exe queue_full`。也可以在 `build` 目录运行 `ctest --output-on-failure`。测试源码见 [test_v0.2.2.c](test/test_v0.2.2.c)。

**接入裸机工程。** 将 `core/`、`include/` 和目标平台 Port 目录下的 `.c` 文件加入工程，并将项目根目录及这几个目录加入头文件搜索路径。包含 `framework.h` 后，在启动时调用一次 `Framework_init()`，用 `Subscriber_publish()` 注册回调，再进入 `Framework_loop()`。如果应用自己管理主循环，可以每轮调用一次 `Framework_Step()` 处理一个事件或检查一个 Idle 槽。应用或可屏蔽中断可用 `Event_publish()` 发布事件。

## 这是什么项目？
- 面向资源受限 MCU 的极简裸机事件驱动框架，旨在以极低的 RAM、Flash 和运行时开销，为传统 Super Loop 提供异步事件处理能力。

## 基本原理
Event Queue：存放待处理的事件。
Subscribe Table：存放长期注册的订阅者，不进入事件队列。
IDLE_POOL：存放长期注册的空闲回调，独立于事件系统。

- 框架采用全局 Ring Buffer 作为事件队列。

- Dispatcher 从队列中取出 Event，通过 Subscriber Table 查找对应的订阅者，并执行其回调函数。

- 框架维护独立于事件队列的 IDLE_POOL，用于注册常驻的空闲回调。当事件队列为空时，依次执行这些回调，以支持轻量级后台处理和低功耗休眠

## API 稳定性

在 v1.0.0 发布前，项目不承诺外部 API 的稳定性，升级时可能需要调整调用代码。内核 API 属于内部实现，任何版本都不承诺其稳定性。

## 设计原则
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

