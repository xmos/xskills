---
name: xmos-c-programming
description: Use when writing or reviewing multicore XCORE C with lib_xcore (PAR_JOBS, streaming channels, ports, timers or select), choosing C versus XC, or writing .xc tasks or adapters for XC library interfaces. Covers shared C/XC headers, xccompat.h, XC keyword and array parameter errors, indirect-call stack analysis, and -mcmodel linker errors in XTC Tools 15.3.1.
---

# XMOS C programming (lib_xcore)

**Terminology:** XMOS uses **logical core** to mean a **hardware thread**. This guidance
generally uses "thread" for that hardware execution context. A task or job is software
that executes on a thread, not the hardware resource itself; other execution models
may schedule multiple software tasks on a thread.

**XCORE can be programmed in C or XC.** This skill covers C using `lib_xcore` and the
boundary between C and XC tasks.

The `lib_xcore` APIs below are declared in headers under `xcore/` (installed at
`<XMOS_TOOL_PATH>/target/include/xcore/` — see
[`xmos-toolchain-paths`](../xmos-toolchain-paths/SKILL.md)), and rely on the XS3 concepts described
in [`xmos-xs3-architecture`](../xmos-xs3-architecture/SKILL.md) (threads, channels, ports, timers).

For DSP/numeric code, investigate compatible `lib_xcore_math` operations before
writing equivalent implementations; see
[`xmos-numeric-programming`](../xmos-numeric-programming/SKILL.md).

The C resource examples apply **within a single tile**. For multi-tile applications, including the
required XC `main()` placement layer, see
[`xmos-multi-tile-architecture`](../xmos-multi-tile-architecture/SKILL.md).

## C and XC interoperability

- Where a dependency exposes an XC `interface`, keep its client, `select` and notification
  handling in a small `.xc` task. Put portable logic in C behind ordinary functions; a library
  interface declaration does not become a C API by including its header.
- Use a shared header and the XTC Tools `xccompat.h` declarations where appropriate (for example,
  `REFERENCE_PARAM(int, value)` is an XC reference and a C/C++ pointer). Guard C linkage with
  `#ifdef __cplusplus` if the shared functions are used from C++.
- `port` and `on` are XC keywords. Avoid them as identifiers in `.xc` and in shared headers
  when a C identifier causes an XC parse error.
- Match the interface's array declaration exactly. For an explicitly sized parameter, use a
  buffer of the declared size and pass its valid data length separately if the API accepts one.
  For a length-dependent declaration such as `uint8_t buffer[length]`, pass a length that fits
  the actual buffer. Do not substitute casts for a checked bound across the C/XC boundary.

See [Calling between C/C++ and XC](https://www.xmos.com/documentation/XM-014363-PC/html/prog-guide/prog-ref/calling-between-c-xc/calling.html)
and the installed `xccompat.h` for supported argument mappings. For `timerafter`, wraparound
and XC timer cases, see [`xmos-real-time-programming`](../xmos-real-time-programming/SKILL.md).

## Parallel tasks: `xcore/parallel.h`

```c
#include <xcore/parallel.h>

DECLARE_JOB(worker, (int, int));

void worker(int id, int iterations) { /* ... */ }

void run(void) {
    PAR_JOBS(
        PJOB(worker, (0, 100)),
        PJOB(worker, (1, 100))
    );
    // implicit join here: PAR_JOBS returns once every job has returned
}
```

- Budget threads on the **current tile**: the first `PJOB` reuses the calling thread, so `N`
  jobs need `N - 1` additional threads. If the link-time check reports `Constraints check FAILED`,
  compare `Cores available` with `used` for that tile.
- Jobs return `void`; communicate through channels or pass disjoint output storage
  whose lifetime extends until the jobs join, then read the results after `PAR_JOBS` returns.
- The threads in a `PAR_JOBS` are implicitly created with a **synchroniser** that implements
  barrier synchronisation. If the algorithm requires the threads to
  go through a barrier, for example in a loop, then an extra parameter
  `PAR_SYNC` must be passed to each thread. It is of type `synchronizer_t`
  and the barrier is passed by each thread calling
  `par_jobs_synchronize(...)` on the synchroniser.

For macro usage and examples, see the XTC programming guide's
[Parallel execution](https://www.xmos.com/documentation/XM-014363-PC/html/prog-guide/quick-start/c-programming-guide/index.html#parallel-execution) section.

<!-- Maintainer follow-up (XTC documentation issue 67): once the corrected guide is public,
review the thread-budgeting note and keep any troubleshooting advice the guide does not cover. -->

## Channels: `xcore/channel.h`

```c
#include <xcore/channel.h>
#include <xcore/parallel.h>
#include <stdint.h>

DECLARE_JOB(sender, (chanend_t));
DECLARE_JOB(receiver, (chanend_t, uint32_t *));

void sender(chanend_t c) {
    chan_out_word(c, 42);
}

void receiver(chanend_t c, uint32_t *result) {
    *result = chan_in_word(c);
}

int main(void) {
    channel_t c = chan_alloc();
    if (c.end_a == 0) {
        return 1;   // allocation failed; both endpoints are zero
    }
    uint32_t result = 0;
    PAR_JOBS(
        PJOB(sender, (c.end_a)),
        PJOB(receiver, (c.end_b, &result))
    );
    chan_free(c);   // both jobs have returned
    return result == 42 ? 0 : 1;
}
```

- Standard channels are **blocking/handshaking**. Run the peers concurrently and match
  sends and receives in order and width (e.g. `chan_out_word()` with `chan_in_word()`).
  Mismatches can deadlock or trap; see the
  [C programming guide's channel examples](https://www.xmos.com/documentation/XM-014363-PC/html/prog-guide/quick-start/c-programming-guide/index.html#channels).
- `xcore/channel_streaming.h` provides `s_chan_*` equivalents with no handshake, for higher
  throughput and less synchronisation.
  Free streaming channels as soon as possible — they hold switch routing capacity open,
  which can starve other traffic if left allocated.

## Ports: `xcore/port.h`

Port handles come from `platform.h`/`xs1.h` (e.g. `XS1_PORT_4D`).

```c
#include <xcore/port.h>
#include <xs1.h>

port_t p = XS1_PORT_1A;
port_enable(p);
port_out(p, 1);
port_set_trigger_in_not_equal(p, 0);
port_in(p);                           // wait for a nonzero input
port_disable(p);
```

For clock blocks on XTC Tools 15.3.1, include `<xs1.h>` before
[`<xcore/clock.h>`](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/libraries/lib-xcore-api/lib-xcore-api.html#xcore-clock-h)
to avoid an undeclared `XS1_CLK_REF` or `XS1_CLK_XCORE` error.

On XS3, a native 16-bit port supports a 16-bit buffered transfer; setting that width on a
narrower port traps (verified in XTC 15.3.1 xsim). The XTC 15.3 API entries for
[`port_start_buffered()`](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/libraries/lib-xcore-api/lib-xcore-api.html#c.port_start_buffered)
and [`port_set_transfer_width()`](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/libraries/lib-xcore-api/lib-xcore-api.html#c.port_set_transfer_width)
omit the native 16-bit case.

<!-- Maintainer follow-up (lib_xcore issue 83; XTC documentation issue 69): once the
corrected API reference is public, replace this discrepancy note with a pointer to it. -->

For buffered timed input, pass the **last sample's port timestamp** to `port_in_at_time()`.
For example, a 32-bit word sampled on consecutive clocks on a 1-bit port ends 31 ticks after
its first sample. See
[AN03003, section 7](https://www.xmos.com/documentation/XM-015262-AN/html/doc/rst/an03003.html).
This was verified in XTC 15.3.1 xsim; the
[XTC 15.3 API reference](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/libraries/lib-xcore-api/lib-xcore-api.html#c.port_in_at_time)
incorrectly describes the timestamp as the start of buffered capture.

<!-- Maintainer follow-up (lib_xcore issue 82; XTC documentation issue 68): once the
corrected API reference is public, remove the discrepancy note and point to that reference. -->

After a buffered `port_out()`, `port_get_trigger_time()` can still report the previous
transfer. Use [`port_sync()`](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/libraries/lib-xcore-api/lib-xcore-api.html#c.port_sync)
before reading the new timestamp. It marks the start of the transfer, even though the sync
waits for the transfer to finish. When scheduling from that timestamp, allow for the clocks
already spent shifting the transfer and the time needed to queue the next outputs. The
three-tick lead in [AN03002 §3](https://www.xmos.com/documentation/XM-015260-AN/html/doc/rst/an03002.html)
missed the deadline at a 25 MHz port clock with `-O0` in XTC 15.3.1 xsim and waited for the
port counter to wrap.

<!-- Maintainer follow-up (AN03002 issue 3): once the corrected application note is public,
replace the discrepancy note with a pointer to the corrected example. -->

## Hardware timers: `xcore/hwtimer.h`

```c
#include <xcore/hwtimer.h>

// Within a function returning an error code:
hwtimer_t t = hwtimer_alloc();
if (t == 0) {
    return 1;
}
hwtimer_delay(t, 1000);            // delay in reference-clock ticks
uint32_t now = hwtimer_get_time(t);
hwtimer_free(t);
```

Use hardware timers for delays and timed I/O instead of busy-loops. See
[`xmos-real-time-programming`](../xmos-real-time-programming/SKILL.md) for deadline scheduling, and
[`xmos-debugging-profiling`](../xmos-debugging-profiling/SKILL.md) for using a hardware timer to
manually measure the elapsed time of a specific code span.

## Waiting on multiple resources: `xcore/select.h`

```c
#include <xcore/select.h>

SELECT_RES(
    CASE_THEN(c.end_a, on_channel),
    CASE_THEN(p,        on_port)
) {
on_channel:
    // handle channel event
    continue;   // go back to waiting
on_port:
    // handle port event
    break;      // exit the select block
}
```

`select` lets one thread wait on channels, ports, and timers simultaneously and react to
a ready event — this is the idiomatic alternative to polling on XS3. Use
`CASE_GUARD_THEN` to make a case conditional on a runtime guard expression. Use the guard to
disable a timer case: `hwtimer_clear_trigger_time()` clears its deadline, leaving an enabled
timer case immediately ready.

This example shows dispatch structure only. Each handler must perform the appropriate
resource operation: consume channel input, or read the port and update its trigger
condition as required. Selecting an event does not perform those operations automatically.
For a recurring timer case, read the timer and set its next deadline with
`hwtimer_change_trigger_time()` before waiting again, as shown in the
[XTC select example](https://www.xmos.com/documentation/XM-014363-PC/html/prog-guide/prog-ref/cheat.html#select-blocks).

If multiple events are ready, `SELECT_RES` does not guarantee which is selected
(`SELECT_RES_ORDERED` provides priority ordering at extra cost). Keep handlers bounded;
blocking or lengthy work delays other events serviced by the same thread (see
[`xmos-real-time-programming`](../xmos-real-time-programming/SKILL.md) for event-loop budgets). See the
[lib_xcore select documentation](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/libraries/lib-xcore-api/lib-xcore-api.html#c.SELECT_RES)
for complete examples and ordering options.

## Stack size is statically calculated — implications for how you write C

The tools calculate stack requirements at build time where stack frames and callee
requirements are calculable (visible via `xcc -report`, per
[`xmos-build-system`](../xmos-build-system/SKILL.md)). See the
[XTC C guide's stack guidance](https://www.xmos.com/documentation/XM-014363-PC/html/prog-guide/quick-start/c-programming-guide/index.html)
for the analysis and manual-bound mechanisms.

- **Keep stack frames bounded and analysable.** Variable-length arrays and other
  runtime-sized frames can prevent automatic bounds. Heap policy is a separate issue;
  see [`xmos-embedded-c-practices`](../xmos-embedded-c-practices/SKILL.md).
- **No unbounded/indirect recursion** — the compiler cannot bound stack usage for it.
- In rare cases requiring manual control, stack size can be set explicitly via an assembler symbol
  (`.set myfunc.nstackwords, <expr>`, supporting `+`, `*`, `$M` (max), `$A` (align-up) operators) —
  prefer letting the compiler calculate this automatically wherever possible.

### Function pointer groups

For automatic sizing of an indirect call, put `__attribute__((fptrgroup("name")))` on
the pointer declaration used at the call (a variable, struct member or parameter) and on
every function that can be called through it. XTC Tools 15.3.1 does not accept this
attribute on a typedef. The stack analysis uses the largest requirement among the
functions annotated as members of the group.

`-Werror=xcore-fptrgroup` catches calls through unannotated pointers; it does not check
whether all possible target functions are in the group. Keep this warning enabled when
relying on computed bounds. A missing target can silently underestimate the stack.
Audit assignments, callback registrations and dispatch tables for each supported build
configuration before removing a manual stack bound.

Use `__attribute__((fptrgroup("name", 1)))` on the pointer declaration to enable
runtime membership checking, and exercise the callback paths in tests. This checks
the targets actually called; keep the assignment audit for paths the tests do not
exercise. See [Function pointers in the XTC Programming Guide](https://www.xmos.com/documentation/XM-014363-PC/html/prog-guide/prog-ref/cheat.html#function-pointers).

## Memory models

`-mcmodel=small|large|hybrid` controls how `xcc` generates code to access data and call functions.
It's a **per-source-file (translation unit) setting**, not a whole-program one — though in practice
most applications compile every file under the same model. See
[`xmos-build-system`](../xmos-build-system/SKILL.md) for setting this via `APP_COMPILER_FLAGS`.

- **`small` (default)** — assumes all of a tile's statically-allocated data fits in one contiguous
  256KB region, and that branch targets are within 128KB (single-issue) or 256KB (dual-issue —
  see [`xmos-xs3-architecture`](../xmos-xs3-architecture/SKILL.md) on dual-issue). Generates the most
  efficient code; if either assumption doesn't hold, the **linker** reports an error (not a compile
  error) — that's the signal to switch models, not something to pre-guess.
- **`large`** — data can be spread across multiple/non-contiguous memories (e.g. internal RAM,
  external DDR, software-defined memory — see the memory model in
  [`xmos-xs3-architecture`](../xmos-xs3-architecture/SKILL.md)), and functions anywhere in memory can be
  called. Generates less efficient data-access and call code than `small`.
- **`hybrid`** — uses efficient small-model code for data accesses the compiler can prove are safe,
  falling back to large-model access otherwise; function calls always use large-model code. Lets
  one file efficiently access a contiguous area (typically internal RAM) while still reaching
  other memories, but the set of accesses eligible for the efficient path is limited — e.g. C
  `extern` variables always get large-model (less efficient) access even under `hybrid`.
- **Indirect access (via a pointer) always works under any model**, regardless of where the
  pointee lives — the contiguous-size restriction only applies to direct access to an object by
  name. This is why `small` is often still viable even when a small amount of data lives outside
  the 256KB region, as long as it's only ever reached through a pointer.

Prefer the `small` default; only move to `hybrid`/`large` when the linker actually reports a
size/range error, or the application deliberately spans multiple memory types (e.g. external RAM)
and needs to access them directly by name rather than through a pointer.
