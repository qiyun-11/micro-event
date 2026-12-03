Minimal Event Bus

I posted this shit on github.
这句话并不是空穴来风，而是刚刚在油管看了face-hh老哥的直播，再加上他刚刚回了我极其抽象的issue有感而发

## 这是什么项目？
- 面向资源受限 MCU 的极简裸机事件驱动框架，旨在以极低的 RAM、Flash 和运行时开销，为传统 Super Loop 提供异步事件处理能力。

## 基本原理
Event Queue：存放待处理的事件。
Subscribe Table：存放长期注册的订阅者，不进入事件队列。
IDLE_POOL：存放长期注册的空闲回调，独立于事件系统。

- 框架采用全局 Ring Buffer 作为事件队列。

- Dispatcher 从队列中取出 Event，通过 Subscriber Table 查找对应的订阅者，并执行其回调函数。

- 框架维护独立于事件队列的 IDLE_POOL，用于注册常驻的空闲回调。当事件队列为空时，依次执行这些回调，以支持轻量级后台处理和低功耗休眠

## 设计原则
- No Dynamic Allocation：不使用动态内存分配，所有框架资源静态分配。

- No Preemption：不提供抢占式调度，不分配独立任务栈，所有 Handler 共享主循环调用栈。

- No Mandatory Hardware Resources：不强制占用任何硬件定时器或其他外设。

- No Software Timer：框架不提供软件定时器，时间管理交给应用层。

- Interrupt-driven Wakeup：CPU 休眠后的唤醒依赖硬件中断。可以选择使用 SysTick 提供周期性兜底唤醒，但不强制要求。

- Minimalism：优先保持架构简单，不为未经验证的性能需求引入额外复杂度

- Design Philosophy
- Never break userspace.
- Keep it minimal.

- Just for fun.

