---
name: xmos-embedded-c-practices
description: Use when writing or reviewing embedded C for XMOS/XCORE for general correctness and safety -- assertions and runtime validation (lib_xassert, assert.h, NDEBUG), avoiding dynamic allocation, sizing stacks, avoiding unbounded recursion, event-driven waiting, VPU-based memory copies/fills, choosing lightweight printing/logging and real-time hygiene. Numeric/DSP choices are in xmos-numeric-programming. Complements xmos-c-programming for lib_xcore-specific APIs.
---

# Embedded C practices for XMOS

General embedded-C discipline, specialized for why it matters on XS3/XCORE specifically. See
[`xmos-c-programming`](../xmos-c-programming/SKILL.md) for the XMOS-specific `lib_xcore` APIs these
practices apply to.

## No dynamic memory allocation

Do not use `malloc`/`free`/`calloc`/`realloc`/C++ `new`/`delete` in XMOS application code; use
static allocation (globals, `static` locals) or bounded stack allocation instead.
Check the selected implementation of library calls when hidden allocation matters;
do not infer allocation behaviour from a function name alone.

This is a determinism and memory-budgeting policy, not a claim that the toolchain
cannot compile heap-using code or calculate its call-stack requirements. Heap usage
and stack analysis are separate concerns. If a dependency cannot meet the policy,
identify that incompatibility rather than silently making an exception. A dedicated
thread does not isolate heap or memory-corruption consequences: threads on a tile
share memory. Any explicitly requested exception needs tile-wide memory, timing and
concurrency analysis. Prefer a fixed maximum size where possible. A
particular issue with dynamic memory allocation is fragmentation of the
heap, which is non-deterministic in the context of multiple hardware
threads allocating from a single pool.

## Budget memory per tile

Use the build's `-report` output to compare each tile's code, data and stack use
against its available memory. Compare the same target and build configuration before
and after a change. Charge static pools and buffers to the tile that holds them;
spare memory on another tile does not count. A pool that fits at link time may still
run out at peak load: measure its high-water mark or check for allocation failures
under realistic load.

## Bounded stacks: avoid unbounded/indirect recursion

Recursion whose depth the compiler cannot bound at compile time defeats static stack-size
calculation. Prefer iteration. A programmer-known recursion bound does not itself
prove that automatic analysis can establish it. Avoid variable-length arrays and
`alloca` in automatically sized tasks. Follow the
[XTC C guide](https://www.xmos.com/documentation/XM-014363-PC/html/prog-guide/quick-start/c-programming-guide/index.html)
when an explicit worst-case stack requirement is unavoidable, accounting for callees
and launched jobs. Review `-report` results and distinguish calculated from manually
asserted bounds; see [`xmos-c-programming`](../xmos-c-programming/SKILL.md).

## Function pointers

Prefer a direct call where possible. For an indirect call, annotate the pointer declaration and
all possible target functions. See [function pointer groups](../xmos-c-programming/SKILL.md#function-pointer-groups)
for the required annotations and how to verify group membership before relying on a calculated stack.

## Prefer event-driven waiting over polling

Busy-wait loops consume a hardware thread's execution slots rather than allowing other
threads to use them, and are not necessary given XS3's hardware event model. Use `select`
(`xcore/select.h`) or blocking channel/port operations to wait for events instead of spinning — see
[`xmos-c-programming`](../xmos-c-programming/SKILL.md) and
[`xmos-xs3-architecture`](../xmos-xs3-architecture/SKILL.md).

## Numeric representations

Fixed-point versus floating-point choices, `double` and 64-bit division in real-time loops, and
`lib_xcore_math` selection are covered in
[`xmos-numeric-programming`](../xmos-numeric-programming/SKILL.md).

## Bulk memory moves and fills

Profile first, then consult the project's selected `lib_xcore_math` version for
available copy/fill operations and their contracts. Verify alignment, overlap
restrictions, lengths, boundary behaviour and return type before replacing a standard
library call; do not assume helper names or constraints are identical across versions.

A typed element fill is not generally equivalent to the byte
pattern written by `memset()`. Check element counts versus byte counts and the intended
values. Measure the actual workload rather than assuming a universal speedup; see
[`xmos-debugging-profiling`](../xmos-debugging-profiling/SKILL.md).

## Printing and diagnostic logging

Use [`xmos-printing-logging`](../xmos-printing-logging/SKILL.md) for printing API selection,
library diagnostics, buffering and host-I/O transport guidance.

## Assertions and runtime validation

Follow the project's existing assertion convention. For new XMOS code, use
[`lib_xassert`](https://www.xmos.com/libraries/lib_xassert). Its guide explains
xassert units, `xassert()`, `unreachable()`, `fail()` and timing assertions,
their build controls, and use alongside `<assert.h>`. Read it for the selected
version rather than guessing macro names.

Decide what kind of check each condition needs:

- **Known at compile time:** use `_Static_assert` (C11 or later).
- **Internal invariant or caller contract:** use an assertion.
- **Malformed input, device errors and other expected runtime failures:** use
  always-active validation and normal error handling. A build may disable
  assertions.
- **Required work** (initialisation, reads, state changes): keep it outside
  assertion expressions, which are not evaluated when checks are disabled.

For example, validate the length supplied by the caller and assert the internal
pointer contract separately:

```c
#define XASSERT_UNIT RX
#include <stddef.h>
#include <xassert.h>

int accept_length(unsigned length, unsigned capacity, unsigned *accepted)
{
    if (length > capacity) {
        return -1;
    }
    xassert(accepted != NULL);  // Internal callers must supply an output pointer.
    *accepted = length;
    return 0;
}
```

Choose release settings deliberately, and check the cost of retained checks
and their messages on time- or memory-constrained builds.

<!-- xmos/xskills#49: Link to Debug and release configurations in the XMOS
Software Ecosystem Guide (XM-015684-PC) once it is published. -->

For traps and test verdicts, see
[`xmos-debugging-profiling`](../xmos-debugging-profiling/SKILL.md) and
[`xmos-testing`](../xmos-testing/SKILL.md).

## General real-time hygiene

For timer scheduling, clocked I/O and real-time design, see
[`xmos-real-time-programming`](../xmos-real-time-programming/SKILL.md).

- Keep individual tasks' work per iteration bounded and predictable; avoid operations with
  unpredictable timing (e.g. unbounded loops driven by external input) inside time-critical loops.
- Prefer the compiler/tooling's own facilities for checking resource and stack usage
  (`xcc -report` — see [`xmos-build-system`](../xmos-build-system/SKILL.md)) over manual estimation.
- Use hardware (`xrun`) to validate real peripheral timing and end-to-end system behaviour.
  Simulated cycles can support instruction/timing analysis within the simulator's model, but
  host wall-clock runtime is not target execution time — see
  [`xmos-run-and-simulate`](../xmos-run-and-simulate/SKILL.md).
