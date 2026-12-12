# ISR-to-GPIO Latency Benchmark

## English

The benchmark ran on an STM32F103ZE at 72 MHz with ARMCC 5.06 update 7.
TIM2 triggered every 10 ms, and each run recorded 1,000 samples with a polling
main loop. The framework runs used one subscriber. DWT counted cycles from
just before the ISR called `Event_publish()` to just after the subscriber's
GPIO write. The bare-metal run kept the same TIM2, SysTick, LED, and DWT
settings and measured from just before the ISR set the pending flag to just
after the main loop toggled the LED.

| Build | Change | Mean (cycles) | Best (cycles) | Worst (cycles) |
| --- | --- | ---: | ---: | ---: |
| [`-O2`](cycles_O2.csv) | Multi-file baseline. | 449.778 | 394 | 488 |
| [`-O2 -Otime`](cycles_O2_Otime.csv) | Enabled speed optimization. | 411.465 | 360 | 448 |
| [Cross-module optimization](cycles_O2_Otime_crossmodule.csv) | Enabled cross-module optimization. The samples matched the previous run. | 411.465 | 360 | 448 |
| [Dispatcher pointer](cycles_O2_Otime_crossmodule_dispatcher_ptr.csv) | Passed the event by pointer and removed the unused dispatcher return value. | 366.340 | 342 | 390 |
| [Single header](cycles_single_header.csv) | Compiled the generated STM32F1 header in the benchmark's translation unit. The compiler inlined event publishing, ring-buffer helpers, and dispatch. | 301.579 | 252 | 335 |
| [Single header with inline helpers](cycles_single_header_inline.csv) | Marked queue, ring-buffer, and subscriber lookup helpers `static inline` and removed the redundant index check in `Subscriber_get_from_start()`. The compiler folded queue writes into `Event_publish()` and queue reads into `Framework_Step()`. The ISR still calls `Event_publish()`. | 249.903 | 244 | 303 |
| [`all_static_inline`](cycles_all_static_inline.csv) | Generated all internal functions as `static inline`. The compiler inlined `Queue_init()` into `Framework_init()` and `Subscriber_add()` into `Subscriber_publish()`. The timed path still calls `Event_publish()` and `Framework_Step()`. | 274.250 | 250 | 295 |
| [Partial-inline retests](cycles_static_inline_retest.csv) | Two runs. Each alternated between 303 and 299 cycles for all 1,000 samples. | 301.000 | 299 | 303 |
| [`all_static_inline` retest](cycles_all_static_inline.csv) | Reproduced all 1,000 samples in order. Both runs share the same CSV. | 274.250 | 250 | 295 |
| [Bare-metal flag polling](cycles_without_framework.csv) | The ISR sets a `volatile` flag. The main loop takes the timestamp, clears the flag, and toggles the LED. | 74.000 | 71 | 77 |

The framework changes are cumulative. The first inline-helper build reduced mean latency
from **301.579** to **249.903 cycles** (**4.189 µs** to **3.471 µs** at 72 MHz),
a reduction of **51.676 cycles (17.14%)**. Best and worst latency fell from
**252 to 244** and **335 to 303 cycles**, respectively. The mean for that build is **44.44%** below the multi-file baseline.

Comparing the first run of each build, mean latency for `all_static_inline` was
**24.347 cycles (9.74%)** higher, from **249.903** to **274.250 cycles**
(**3.471 µs** to **3.809 µs** at 72 MHz). The best sample was **6 cycles slower**
(244 to 250), and the worst sample was **8 cycles faster** (303 to 295).

The partial-inline mean varied by **51.097 cycles** between its first run
and its two identical retests. That spread exceeds the gap between the first
runs of the two builds. The repeated latency bands suggest that the timing of
the TIM2 interrupt relative to the main loop's queue check strongly affects this
measurement. When the interrupt enqueues an event after that check, dispatch
waits for the next iteration.

The bare-metal run averaged **74.000 cycles (1.028 µs)**. Compared with the
`all_static_inline` mean of **274.250 cycles (3.809 µs)**, that is
**200.250 cycles (2.781 µs, 73.02%)** lower. Its best and worst samples
were **179 cycles** and **218 cycles** lower, respectively.

**Final release.** The release uses the `all_static_inline` single-header build.
The generator keeps the API declared in `core/framework.h` public and emits
internal functions as `static inline`.

### Dynamic and static tables with SysTick disabled

Each run captured 1,000 samples with SysTick disabled. Both builds used an
eight-slot event queue, one active subscriber, and no Idle callback. The dynamic
build reserved eight slots in each table. The static build used a one-entry
subscriber table and a one-entry Idle table with a null callback.

| Build | Mean (cycles) | Min | Max | Median | P95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Dynamic tables, first run](cycles_dynamic_pools_no_systick.csv) | 278.846 | 236 | 306 | 283 | 306 |
| [Dynamic tables, retest](cycles_dynamic_pools_no_systick_v2.csv) | 278.596 | 236 | 306 | 279 | 306 |
| [Static tables](cycles_const_pools_no_systick.csv) | 286.130 | 243 | 321 | 289 | 321 |

The two dynamic-table means differed by **0.250 cycles**. Their combined mean
was **278.721 cycles (3.871 µs at 72 MHz)** across 2,000 samples. The static-table
run averaged **286.130 cycles (3.974 µs)**, **7.409 cycles (0.103 µs)** higher.
These measurements cover the end-to-end latency of the two builds, which used
different table capacities. The interval includes the wait for the polling loop.

## 中文

测试在主频为 72 MHz 的 STM32F103ZE 上运行，使用 ARMCC 5.06 update 7 编译。
TIM2 每 10 ms 触发一次，主循环持续轮询，每轮采集 1,000 个样本。框架版使用一个订阅者，
DWT 从 ISR 调用 `Event_publish()` 前计时，到订阅回调写入 GPIO 后结束。裸机版沿用相同的
TIM2、SysTick、LED 和 DWT 配置，从 ISR 置标志位前计时，到主循环翻转 LED 后结束。

| 构建配置 | 本轮改动 | 平均（周期） | 最短（周期） | 最长（周期） |
| --- | --- | ---: | ---: | ---: |
| [`-O2`](cycles_O2.csv) | 多文件版本。 | 449.778 | 394 | 488 |
| [`-O2 -Otime`](cycles_O2_Otime.csv) | 编译器优先优化执行速度。 | 411.465 | 360 | 448 |
| [跨模块优化](cycles_O2_Otime_crossmodule.csv) | 开启跨模块优化，样本与上一轮逐条相同。 | 411.465 | 360 | 448 |
| [分发器传指针](cycles_O2_Otime_crossmodule_dispatcher_ptr.csv) | 用指针传递事件，移除分发器未被使用的返回值。 | 366.340 | 342 | 390 |
| [单头文件版](cycles_single_header.csv) | 将生成的 STM32F1 头文件与台架代码放在同一个翻译单元编译。编译器内联了事件发布、环形缓冲操作和分发代码。 | 301.579 | 252 | 335 |
| [单头文件版内联优化](cycles_single_header_inline.csv) | 将队列、环形缓冲区和订阅查找函数声明为 `static inline`，去掉 `Subscriber_get_from_start()` 中重复的下标检查。编译器将入队展开到 `Event_publish()`，将出队展开到 `Framework_Step()`。ISR 仍调用独立的 `Event_publish()`。 | 249.903 | 244 | 303 |
| [`all_static_inline`](cycles_all_static_inline.csv) | 生成器将所有内部函数声明为 `static inline`。编译器把 `Queue_init()` 展开到 `Framework_init()`，把 `Subscriber_add()` 展开到 `Subscriber_publish()`。测量路径仍调用 `Event_publish()` 和 `Framework_Step()`。 | 274.250 | 250 | 295 |
| [部分内联版复测](cycles_static_inline_retest.csv) | 复测两次，每次的 1,000 个样本都按 303、299 周期交替。 | 301.000 | 299 | 303 |
| [`all_static_inline` 复测](cycles_all_static_inline.csv) | 1,000 个样本与首测逐条一致，两轮共用同一份 CSV。 | 274.250 | 250 | 295 |
| [裸机标志位轮询](cycles_without_framework.csv) | ISR 设置 `volatile` 标志位，主循环取时间戳、清除标志位并翻转 LED。 | 74.000 | 71 | 77 |

框架各轮改动依次叠加。首次给部分内部函数加上内联声明后，平均延迟从 **301.579** 降到 **249.903 周期**，
在 72 MHz 下从 **4.189 µs** 降到 **3.471 µs**，减少 **51.676 周期（17.14%）**。
最短延迟从 **252** 降到 **244 周期**，最长延迟从 **335** 降到 **303 周期**。
该版本的平均延迟较多文件基线降低 **44.44%**。

对比两种配置的首测，`all_static_inline` 的平均延迟从 **249.903** 增至 **274.250 周期**，
增加 **24.347 周期（9.74%）**，在 72 MHz 下从 **3.471 µs** 增至 **3.809 µs**。
最短延迟增加 **6 周期**（244 → 250），最长延迟减少 **8 周期**（303 → 295）。

部分内联版的两次复测结果相同，平均延迟较首测增加 **51.097 周期**，超过两种配置首测之间的差距。
反复出现的延迟档位表明，这项测试对 TIM2 中断相对于主循环检查队列的进入时机较为敏感。
如果中断在本轮检查完队列后才把事件入队，框架要等到下一轮才能出队并分发。

裸机版的平均延迟为 **74.000 周期（1.028 µs）**，相比 `all_static_inline` 的 **274.250 周期（3.809 µs）**，
减少 **200.250 周期（2.781 µs，73.02%）**。最短延迟减少 **179 周期**，最长延迟减少 **218 周期**。

**最终发行版。** 采用 `all_static_inline` 单头文件构建。生成器保留 `core/framework.h`
声明的公开 API，其余内部函数统一声明为 `static inline`。

### 关闭 SysTick 后的动态表与静态表实测

三轮都关闭 SysTick，每轮采集 1,000 个样本。两个构建都使用 8 槽事件队列、一个有效订阅者，
且没有 Idle 回调。动态版的两张表各预留 8 槽。静态版的两张表各有一个表项，Idle 表项为空。

| 构建 | 平均（周期） | 最小 | 最大 | 中位数 | P95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| [动态表首测](cycles_dynamic_pools_no_systick.csv) | 278.846 | 236 | 306 | 283 | 306 |
| [动态表复测](cycles_dynamic_pools_no_systick_v2.csv) | 278.596 | 236 | 306 | 279 | 306 |
| [静态表实测](cycles_const_pools_no_systick.csv) | 286.130 | 243 | 321 | 289 | 321 |

动态表两轮的平均值相差 **0.250 周期**，合并 2,000 个样本后的平均值为
**278.721 周期（72 MHz 下为 3.871 µs）**。静态表这轮平均为 **286.130 周期（3.974 µs）**，
多 **7.409 周期（0.103 µs）**。这组数据比较的是表容量不同的两种构建的端到端延迟，
计时包含主循环轮询等待。
