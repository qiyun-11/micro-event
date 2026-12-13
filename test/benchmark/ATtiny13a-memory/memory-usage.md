# ATtiny13A memory footprint / ATtiny13A 内存占用

[English](#english) · [中文](#中文) · [Build / 编译](#build) · [main.c](main.c) · [firmware.map](firmware.map)

## English

The complete example uses **556 B of Flash (54.3%)** and **16 B of static
SRAM (25%)**. That leaves 468 B of Flash and 48 B of SRAM before stack use.
The [linker map](firmware.map) covers the default AVR startup code, the
framework and the application together.

This build uses the [AVR single header](../../../micro_event_avr.h) with
4 event slots, 4 subscriber slots and 2 Idle slots. Both tables are static
and all entries are active. Timer0 compare A samples PB3 to select one of
two event types and PB4 to select front or back insertion. Each event runs
two callbacks that toggle PB0 and PB1. When the queue is empty, two Idle
callbacks alternate between setting and clearing PB2.

### Where the bytes go

| Resource | Bytes | Evidence in the image |
| --- | ---: | --- |
| Flash | 272 | `main`, including the inlined event loop and dispatch |
| Flash | 198 | `__vector_6`, including both queue insertion paths |
| Flash | 28 | Two subscriber handlers (10 B each) and two Idle callbacks (4 B each) |
| Flash | 4 | `IDLE_queue_const`, two function pointers |
| Flash | 54 | Vectors (20 B), initialization (28 B), default interrupt handler (2 B) and exit code (4 B) |
| SRAM | 15 | `evt_buf` at `0x61–0x6F`, four 3 B events plus `head`, `tail` and `count` |
| SRAM | 1 | `IDLE_queue_read_idx` at `0x60` |

With short enums, each event holds a 1 B type and a 2 B payload pointer.
The two tables use `const __flash`. LTO turns the four fixed subscriptions
into branches and direct calls, so `subscriber_pool_const` occupies no
separate storage in this image. The Idle table remains in Flash. All 16 B
of static SRAM belong to the framework. Payload objects would be extra.

In the map, `.text` is `0x22C` bytes and `.bss` is `0x10` bytes.
`.data`, `.noinit` and `.eeprom` are empty. Subtract `0x800000` from
the SRAM symbol addresses to get AVR data addresses. The percentages use
the [ATtiny13A's physical capacities][device] of 1,024 B Flash and 64 B SRAM.
The generic linker region lengths can be larger.

### Stack estimate

The stack grows down from `0x9F`. The following bound comes from the linked
disassembly and the [AVR return-address rules][stack].

| Deepest execution path | Added stack | Running total |
| --- | ---: | ---: |
| Startup calls `main` | 2 B | 2 B |
| `main` saves r28 and r29 and reserves 3 B | 5 B | 7 B |
| One subscriber or Idle callback is active | 2 B | 9 B |
| Timer0 interrupts that callback, saving a return address and 11 bytes via `push` | 13 B | **22 B** |

The callbacks run sequentially. The ISR makes no calls and keeps interrupts
disabled. With no recursion, nested interrupts or heap, **26 B remain**
at the estimated peak (64 − 16 − 22). This is a static estimate for this
ELF. Recheck it after changing the callbacks, ISR or compiler options.

## 中文

完整示例占用 **556 B Flash（54.3%）** 和 **16 B 常驻 SRAM（25%）**。
Flash 还剩 468 B，计入运行时栈之前还剩 48 B SRAM。
[链接 MAP](firmware.map) 的统计范围包含默认启动代码、框架和应用。

示例使用 [AVR 单头文件](../../../micro_event_avr.h)，配置 4 个事件槽、4 个订阅槽、
2 个 Idle 槽。两张表都采用静态模式，所有槽位均已使用。Timer0 比较匹配 A 中断
读取 PB3 选择事件类型，读取 PB4 选择队首或队尾插入。每种事件都触发两个回调，
分别翻转 PB0 和 PB1。队列为空时，两个 Idle 回调交替置位和清零 PB2。

### 内存明细

| 资源 | 字节数 | 具体用途 |
| --- | ---: | --- |
| Flash | 272 | `main`，包含内联的事件循环和分发逻辑 |
| Flash | 198 | `__vector_6`，包含两条入队路径 |
| Flash | 28 | 两个订阅回调各 10 B，两个 Idle 回调各 4 B |
| Flash | 4 | `IDLE_queue_const` 的两个函数指针 |
| Flash | 54 | 向量表 20 B、启动初始化 28 B、默认中断处理 2 B、退出代码 4 B |
| SRAM | 15 | `evt_buf` 位于 `0x61–0x6F`，4 个事件各 3 B，另有 `head`、`tail`、`count` 各 1 B |
| SRAM | 1 | Idle 读取游标 `IDLE_queue_read_idx` 位于 `0x60` |

启用短枚举后，每个事件由 1 B 事件类型和 2 B 载荷指针组成。两张表均使用
`const __flash`。本次构建中，LTO 将 4 条固定订阅展开为条件分支和直接调用，
`subscriber_pool_const` 没有单独占用存储空间。Idle 表仍保留在 Flash 中。
16 B 常驻 SRAM 全部由框架使用，应用自行存放的载荷数据需要另计。

MAP 中 `.text` 为 `0x22C` 字节，`.bss` 为 `0x10` 字节，`.data`、`.noinit`
和 `.eeprom` 均为空。SRAM 符号地址减去 `0x800000` 即为 AVR 数据地址。
通用链接脚本列出的区域可能比芯片实际容量大，本文按 [ATtiny13A 数据手册][device]
给出的 1,024 B Flash 和 64 B SRAM 计算占用率。

### 栈峰值估算

栈从 `0x9F` 向低地址增长。根据最终 ELF 的反汇编和[返回地址压栈规则][stack]，
最深路径出现在 Timer0 打断回调时。

| 执行位置 | 新增栈占用 | 累计 |
| --- | ---: | ---: |
| 启动代码调用 `main` | 2 B | 2 B |
| `main` 保存 r28、r29，另分配 3 B 局部空间 | 5 B | 7 B |
| 正在执行一个订阅回调或 Idle 回调 | 2 B | 9 B |
| Timer0 中断压入 2 B 返回地址，ISR 执行 11 次 `push` | 13 B | **22 B** |

各回调依次执行，ISR 内没有其他函数调用，也没有重新开中断。在无递归、
无中断嵌套、无堆分配的条件下，预计栈峰值时还剩 **26 B SRAM**
（64 − 16 − 22）。这是对本次 ELF 的静态分析，未在实板测量栈水位。
修改回调、中断或编译选项后需要重新核算。

## Build

Run the PowerShell block below from the repository root with Python 3 and
Arduino AVR GCC 7.3.0. Adjust `$bin` for your installation. The [generator](../../../tools/generate_single_header.py)
defaults to `-arm` (`micro_event.h`). Use `-avr` for `micro_event_avr.h`.
Here `--output` puts the AVR header next to the benchmark's own `config.h`
under `build/`, leaving the root configuration untouched. Timer0 is set up
by the application. Leave `SYS_1MS_WAKEUP` undefined.

在仓库根目录打开 PowerShell，使用 Python 3 和 Arduino AVR GCC 7.3.0
执行以下命令。按安装位置调整 `$bin`。[生成器](../../../tools/generate_single_header.py)默认使用 `-arm` 生成
`micro_event.h`，指定 `-avr` 生成 `micro_event_avr.h`。这里通过 `--output`
将 AVR 头文件和台架专用 `config.h` 放在同一个构建目录中，保留仓库根目录的配置。
示例自行配置 Timer0，保持 `SYS_1MS_WAKEUP` 未定义。

```powershell
$bin = Join-Path $env:LOCALAPPDATA 'Arduino15\packages\arduino\tools\avr-gcc\7.3.0-atmel3.6.1-arduino7\bin'
$out = 'build/ATtiny13a-memory'
New-Item -ItemType Directory -Force -Path $out | Out-Null

python tools/generate_single_header.py -avr --output "$out/micro_event_avr.h"
if ($LASTEXITCODE) { throw 'Header generation failed' }

@'
#ifndef EVENTS_CONFIG_H
#define EVENTS_CONFIG_H
#define MAX_EVENTS 4
#define MAX_SUBSCRIBERS 4
#define MAX_IDLE_EVENTS 2
#define USE_CONST_SUB_POOL
#define USE_CONST_IDLE_POOL
#define PLATFORM_CONST const __flash
#define PLATFORM_CONST_SUB PLATFORM_CONST
#define PLATFORM_CONST_IDLE PLATFORM_CONST
#endif
'@ | Set-Content -Encoding ascii -Path "$out/config.h"

& "$bin/avr-gcc.exe" -mmcu=attiny13a -std=gnu11 -O3 -flto -fshort-enums `
    -ffunction-sections -fdata-sections -mrelax -Wall -Wextra -Werror `
    '-Wl,--gc-sections' -Xlinker "-Map=$out/firmware.map" "-I$out" `
    test/benchmark/ATtiny13a-memory/main.c -o "$out/firmware.elf"
if ($LASTEXITCODE) { throw 'AVR build failed' }

& "$bin/avr-objcopy.exe" -O ihex -R .eeprom "$out/firmware.elf" "$out/firmware.hex"
& "$bin/avr-size.exe" -C --mcu=attiny13a "$out/firmware.elf"
& "$bin/avr-nm.exe" -S --size-sort "$out/firmware.elf"
& "$bin/avr-objdump.exe" -d "$out/firmware.elf" | Set-Content -Encoding ascii "$out/firmware.lst"
```

The build links `crtattiny13a.o` automatically. Check `firmware.map` for
section sizes and `firmware.lst` for stack usage. The archived map abbreviates
local paths. Temporary object names may differ on each build.

工具链自动链接 `crtattiny13a.o`。用 `firmware.map` 核对各段大小，用
`firmware.lst` 核对栈占用。归档 MAP 中的本机路径已简化，重新编译时临时目标
文件名可能变化。

[device]: https://www.microchip.com/content/dam/mchp/documents/MCU08/ProductDocuments/DataSheets/ATtiny13A-Data-Sheet-DS40002307A.pdf
[stack]: https://www.microchip.com/content/dam/mchp/documents/MCU08/ProductDocuments/DataSheets/ATtiny13A-Data-Sheet-DS40002307A.pdf#page=17
