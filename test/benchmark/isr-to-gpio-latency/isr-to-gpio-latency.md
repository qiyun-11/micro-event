# ISR-to-GPIO Latency Benchmark

## English

The STM32F103ZE ran at 72 MHz. The first two tables cover ARMCC 5.06 update 7
(AC5). The final table compares two Arm Compiler 6.16 (AC6) builds.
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

### AC6 static tables and bare-metal polling with SysTick disabled

With `-O3` and link-time optimization (LTO), micro-event averaged **82.500 cycles**
and bare-metal polling averaged **38.505 cycles**. The framework added
**43.995 cycles (0.611 µs at 72 MHz)** on average in these runs. The gap
includes differences in how long each main loop took to detect pending work.

TIM2 fired every 10 ms. Each run recorded 1,000 samples with SysTick
disabled. The static build used eight event slots, one subscriber and one
null Idle entry. In the bare-metal build, the ISR set a `volatile` flag. The
main loop read the timestamp and cleared the flag in a critical section.
DWT measured from just before publishing the event or setting the flag
to just after the GPIO write. Both builds stored samples in a `volatile` array.

| Build | Mean (cycles) | Best | Worst | Median | P95 | Mean (µs) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [Static tables (8/1/1)](cycles_ac6_o3_static.csv) | 82.500 | 82 | 83 | 82.5 | 83 | 1.146 |
| [Bare-metal flag polling](cycles_ac6_o3_without_framework.csv) | 38.505 | 38 | 44 | 38.5 | 39 | 0.535 |

**Reproducing the AC6 setup.** The checked-in [framework example](testbench/tb_benchmark.c) uses dynamic registration. For this run, set `MAX_EVENTS`, `MAX_SUBSCRIBERS` and `MAX_IDLE_EVENTS` to 8, 1 and 1, enable both static table options and leave `SYS_1MS_WAKEUP` undefined. Remove the `Subscriber_publish()` call, declare `time` as `static volatile uint32_t time[1000]` and define these tables at file scope after `sub_handler`.

```c
PLATFORM_CONST_SUB subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS] = {
    {.subscribe_evt = NORMAL_EVT_0, .handler = sub_handler}
};
PLATFORM_CONST_IDLE IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS] = {NULL};
```

Build the [polling example](testbench/tb_without_framework.c) separately, omitting its `SysTick_Config()` block. The two CSV files record the measured builds. Timing may change with code layout and interrupt phase.

The static build alternated between 83 and 82 cycles, 500 times each.
The first bare-metal sample took 44 cycles and is included in all statistics.
The remaining 999 samples alternated between 38 cycles (500 samples) and
39 cycles (499 samples).

Mean latency for the static build fell from **286.130 cycles** with AC5 to
**82.500 cycles** with AC6, a reduction of **203.630 cycles (71.17%)**.
In the AC6 disassembly, `Event_publish()` was inlined
into `TIM2_IRQHandler()`, and `Framework_Step()`, dispatch and the subscriber
callback were inlined into `main()`. Compiler settings and interrupt timing also affect this comparison.

## 中文

测试平台为主频 72 MHz 的 STM32F103ZE。前两张表记录 ARMCC 5.06 update 7（AC5）的结果，
最后一张表对比用 Arm Compiler 6.16（AC6）编译的两个版本。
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

### AC6 关闭 SysTick 后的静态表与裸机轮询对比

两版均使用 `-O3` 和链接时优化（LTO）。micro-event 平均延迟为 **82.500 周期**，
裸机轮询为 **38.505 周期**，相差 **43.995 周期（72 MHz 下为 0.611 µs）**。
主循环要等到下一次轮询才能发现事件或标志位，这段等待时间也会影响差值。

两轮都关闭 SysTick，TIM2 每 10 ms 触发一次，各记录 1,000 个样本。静态表版使用 8 个事件槽、
1 个订阅者和 1 个空 Idle 表项。裸机版由 ISR 设置 `volatile` 标志位，主循环在临界区内
读取起始时间戳并清除标志位。DWT 从发布事件或设置标志位前开始计时，到写入 GPIO 后结束。
两版均用 `volatile` 数组保存样本。

| 构建 | 平均（周期） | 最短 | 最长 | 中位数 | P95 | 平均（µs） |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [静态表（8/1/1）](cycles_ac6_o3_static.csv) | 82.500 | 82 | 83 | 82.5 | 83 | 1.146 |
| [裸机标志位轮询](cycles_ac6_o3_without_framework.csv) | 38.505 | 38 | 44 | 38.5 | 39 | 0.535 |

**复现 AC6 配置。** 仓库的[框架示例](testbench/tb_benchmark.c) 使用动态注册。复测时把 `MAX_EVENTS`、`MAX_SUBSCRIBERS`、`MAX_IDLE_EVENTS` 分别设为 8、1、1，开启两张静态表，保持 `SYS_1MS_WAKEUP` 未定义。移除 `Subscriber_publish()` 调用，将采样数组声明为 `static volatile uint32_t time[1000]`，在 `sub_handler` 定义之后、函数体外加入以下两张表。

```c
PLATFORM_CONST_SUB subscriber_t subscriber_pool_const[MAX_SUBSCRIBERS] = {
    {.subscribe_evt = NORMAL_EVT_0, .handler = sub_handler}
};
PLATFORM_CONST_IDLE IDLE_fn IDLE_queue_const[MAX_IDLE_EVENTS] = {NULL};
```

[裸机示例](testbench/tb_without_framework.c) 单独编译，去掉调用 `SysTick_Config()` 的配置块。两份 CSV 对应当时的实测固件，重新构建时，代码布局和中断相位可能影响延迟。

静态表版的样本按 83、82 周期交替，各 500 次。裸机版首个样本为 44 周期，已计入全部统计。
其余 999 个样本按 38、39 周期交替，分别出现 500 次和 499 次。

静态表版的平均延迟从 AC5 的 **286.130 周期** 降至 AC6 的 **82.500 周期**，
减少了 **203.630 周期（71.17%）**。
反汇编显示，AC6 将 `Event_publish()` 内联到 `TIM2_IRQHandler()`，将 `Framework_Step()`、
事件分发和订阅回调内联到 `main()`。两版的实测差值还受编译选项和中断进入时机影响。
