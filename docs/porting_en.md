# Porting Micro Event to a new MCU

This guide describes the small contract a new port must satisfy. Follow it to
avoid the problems that led to removing the broken ESP32_S31 port (see issue #6).

## What a port must provide

A port lives in `port/<name>/porting.h` (and `port/<name>/porting.c` when
needed). It must define these four things:

1. `Port_enter_critical()` returns the saved interrupt state and disables
   interrupts.
2. `Port_exit_critical(saved)` restores the saved state.
3. `Port_Sleep()` puts the CPU to sleep.
4. `Port_1ms_wakeup_config()` (only when `SYS_1MS_WAKEUP` is defined).

Match the types: if `Port_enter_critical()` returns `uint32_t`, then
`Port_exit_critical()` must take `uint32_t`. The existing ports use `uint8_t`
for AVR (SREG) and `uint32_t` for Cortex-M (PRIMASK).

## Rules

- **Save and restore.** `Port_enter_critical()` must save the full interrupt
  state, not just a flag. This supports nesting: each exit restores the value
  saved by its matching entry.
- **Disable on entry.** Interrupts must be disabled before the function
  returns.
- **Sleep works with interrupts off.** `Framework_sleep()` calls `Port_Sleep()`
  while interrupts are disabled. If the CPU needs interrupts enabled to sleep
  (like AVR `sleep_cpu()`), enable them inside `Port_Sleep()` just before
  sleeping, then disable them again after waking. See the AVR port.
- **No multiple definitions.** Put function bodies in `porting.c`, or mark them
  `static inline` in the header. Never define a non-static function in a
  header, or including the header from two `.c` files breaks the link.
- **Return a value.** `Port_enter_critical()` must return the saved state.
  An empty body or a missing return is a bug.
- **`Port_Sleep()` must do something real.** An empty body leaves the CPU
  running and breaks low-power behavior.
- **`SYS_1MS_WAKEUP`.** If your MCU cannot provide a 1 ms periodic wakeup
  easily, make the feature a compile error, like the AVR port does:
  `#error "SYS_1MS_WAKEUP is not supported on ..."`.

## Minimal template

`port/<name>/porting.h`:

```c
#ifndef FRAMEWORK_PORT_H
#define FRAMEWORK_PORT_H

#include <stdint.h>
/* #include <your-device-headers.h> */

static inline uint32_t Port_enter_critical(void)
{
    /* save and disable interrupts */
    uint32_t saved = 0U;
    /* ... */
    return saved;
}

static inline void Port_exit_critical(uint32_t saved)
{
    /* restore saved */
    (void)saved;
}

static inline void Port_Sleep(void)
{
    /* sleep the CPU */
}

#ifdef SYS_1MS_WAKEUP
void Port_1ms_wakeup_config(void);
#endif

#endif
```

`port/<name>/porting.c` (only if needed):

```c
#include "config.h"
#include "porting.h"

#ifdef SYS_1MS_WAKEUP

void Port_1ms_wakeup_config(void)
{
    /* configure the periodic wakeup source */
}

#endif
```

## Registering the port

1. Add a `Port(...)` entry in `tools/generate_single_header.py`.
2. Add a CLI flag (like `-arm` / `-avr`) in the same file.
3. Add a cross-compile job in `.github/workflows/ci.yml` if a toolchain is
   available on GitHub runners.
4. Document the port in `README.md` and `docs/`.

## Checklist before submitting a PR

- [ ] `Port_enter_critical()` and `Port_exit_critical()` types match.
- [ ] `Port_enter_critical()` disables interrupts and returns the saved state.
- [ ] `Port_Sleep()` works while interrupts are disabled.
- [ ] No non-static function is defined in `porting.h`.
- [ ] `SYS_1MS_WAKEUP` either works or raises a clear `#error`.
- [ ] The port compiles cleanly with `-Wall -Wextra -Wpedantic`.
- [ ] The single-header generator produces the new header without errors.
- [ ] A minimal example builds and runs on the target.

## Common pitfalls (from issue #6)

- Defining `spin_lock` or config functions directly in the header causes
  multiple-definition link errors.
- Declaring `Port_enter_critical()` to return a type but not returning a value.
- Leaving `Port_exit_critical()` or `Port_Sleep()` empty.
- Returning the wrong type from `Port_enter_critical()`.
- Including the port header from more than one `.c` file without `static inline`.
