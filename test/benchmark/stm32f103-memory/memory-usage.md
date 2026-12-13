# STM32F103ZE memory footprint / STM32F103ZE 内存占用

## English

These maps capture the v0.3.2 layout. The 68 B queue below included a 1 B
`size` field. In v0.4.0, `MAX_EVENTS` supplies the capacity at compile time.
Structure padding can absorb the byte on STM32F1. The [ATtiny13A report](../ATtiny13a-memory/memory-usage.md)
shows the three remaining queue fields on AVR.

The benchmark used the STM32F103ZE single-header build at 72 MHz, ARM Compiler
5.06 update 7, `-O2 -Otime`, and MicroLIB. The three builds use the same board
support and linker layout, with SysTick disabled. The numbers in each
configuration are the event queue capacity, subscriber slots, and Idle slots.
Each build uses one active subscriber and no Idle callbacks. The remaining
slots in the 8 / 8 / 8 static tables are zero-initialized.

| Build and linker map | Framework RAM (B) | Static tables in Flash (B) | Image RAM (B) | Image Flash (B) |
| --- | ---: | ---: | ---: | ---: |
| [Dynamic 8 / 8 / 8](dynamic-8-8-8.map) | 199 | 0 | 8312 | 2488 |
| [Static 8 / 1 / 1](static-8-1-1.map) | 69 | 16 | 8184 | 2300 |
| [Static 8 / 8 / 8](static-8-8-8.map) | 69 | 128 | 8184 | 2416 |

- **Dynamic 8 / 8 / 8.** The event queue uses 68 B, including 64 B of event
  slots and four 1 B fields. Eight subscriber records use 96 B and eight Idle
  function pointers use 32 B. The subscriber count, Idle count, and Idle cursor
  use 3 B combined.
- **Static 8 / 1 / 1.** The 68 B event queue and the 1 B Idle cursor account
  for all 69 B of framework RAM. The subscriber record uses 12 B of Flash and
  the Idle entry uses 4 B. This rebuild reproduces the earlier latency build's
  RAM and Flash totals and its sample buffer address `0x20000054`.
- **Static 8 / 8 / 8.** Framework RAM remains 69 B. The tables use 96 B and
  32 B of Flash. Compared with the smaller static build, the image gains
  116 B of Flash, including 112 B of table data and 4 B of code.

At the same 8 / 8 / 8 capacity, static tables save **130 B (65.33%)**
of framework RAM. The full image saves **128 B of RAM** after linker
alignment and **72 B of Flash** in this build. The 128 B of static
table data is already included in the image's Flash total.

Image RAM is the linker's `Total RW Size` (RW data + ZI data). It includes the
4,000 B benchmark sample buffer and the 4,096 B reserved stack. Framework RAM
sums the framework's data symbols. Image Flash is the linker's `Total ROM Size`
(code + RO data + initialized RW data).

## 中文

以下 MAP 记录 v0.3.2 的布局，68 B 队列中包含 1 B 的 `size` 字段。
v0.4.0 直接使用编译期常量 `MAX_EVENTS`，STM32F1 上的结构体对齐可能抵消这一字节的节省。
[ATtiny13A 报告](../ATtiny13a-memory/memory-usage.md) 展示了 AVR 上保留三个队列字段后的布局。

台架使用 72 MHz 的 STM32F103ZE、ARM Compiler 5.06 update 7、`-O2 -Otime`、
MicroLIB 和框架单头文件。三个构建使用同一套板级代码和链接布局，均关闭 SysTick。
配置数字依次为事件队列、订阅表和 Idle 表的容量。三个构建都只有一个有效订阅者，
没有 Idle 回调。8 / 8 / 8 静态版中其余表项按零初始化。

| 构建与链接 map | 框架常驻 RAM（B） | 静态表本体 Flash（B） | 整机 RAM（B） | 整机 Flash（B） |
| --- | ---: | ---: | ---: | ---: |
| [8 / 8 / 8 动态表](dynamic-8-8-8.map) | 199 | 0 | 8312 | 2488 |
| [8 / 1 / 1 静态表](static-8-1-1.map) | 69 | 16 | 8184 | 2300 |
| [8 / 8 / 8 静态表](static-8-8-8.map) | 69 | 128 | 8184 | 2416 |

- **8 / 8 / 8 动态表。** 事件队列占 68 B，其中事件槽 64 B，四个队列字段各占 1 B。
  8 个订阅记录占 96 B，8 个 Idle 函数指针占 32 B。订阅计数、Idle 计数和 Idle 读取游标合计 3 B。
- **8 / 1 / 1 静态表。** 框架的 69 B 常驻 RAM 由 68 B 事件队列和 1 B Idle 读取游标组成。
  订阅记录占 12 B Flash，Idle 表项占 4 B。此次复编的整机 RAM、Flash 和采样数组地址
  `0x20000054` 都与前一轮延迟测试使用的构建一致。
- **8 / 8 / 8 静态表。** 框架常驻 RAM 仍为 69 B，订阅表和 Idle 表分别占 96 B 和 32 B Flash。
  相比 8 / 1 / 1 静态版，整机 Flash 多 116 B，其中表数据多 112 B，代码多 4 B。

在同样的 8 / 8 / 8 容量下，静态表节省 **130 B（65.33%）**框架常驻 RAM。
计入链接器对齐后，这次整机 RAM 少 **128 B**，整机 Flash 少 **72 B**。
静态表本体的 128 B 已计入整机 Flash。

整机 RAM 取 map 的 `Total RW Size`（RW 数据 + ZI 数据），包含 4,000 B 采样数组和
4,096 B 预留栈。框架常驻 RAM 按框架数据符号求和。整机 Flash 取 `Total ROM Size`
（代码 + 只读数据 + 有初值的 RW 数据）。
