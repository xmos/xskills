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

Indirect calls through function pointers also defeat static stack-size calculation unless
annotated. If used, mark both the pointer type and every possible target function with
`__attribute__((fptrgroup("name")))` — see
[`xmos-c-programming`](../xmos-c-programming/SKILL.md) for detail. Prefer avoiding indirect calls
where a direct call is possible.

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

Follow the project's existing assertion convention. Use standard `<assert.h>`
where the project relies on `NDEBUG` or needs portable C without XMOS
dependencies. Use [`lib_xassert`](https://www.xmos.com/libraries/lib_xassert)
when an XMOS project needs per-unit controls or timing assertions. Use the
explicit `xassert()` spelling if both headers are used.

| Check | Use |
|---|---|
| A condition known at compile time | `_Static_assert` in C11 or later. |
| An internal invariant or caller contract | `assert()` or `xassert()` with a side-effect-free expression. |
| A path that a correct program cannot reach | `unreachable()`. With ordinary `lib_xassert` assertions disabled, reaching it is still invalid: it becomes a compiler hint. |
| An unrecoverable failure that must trap in every build | `lib_xassert`'s `fail()`, according to the product's failure policy. |
| Malformed input, device errors or other expected runtime failures | Always-active validation and normal error handling. |

Keep required work (such as initialisation, reads and state changes) outside
assertion expressions: disabled checks do not evaluate them. For example,
validate the length supplied by the caller and assert the internal pointer
contract separately:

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

For `lib_xassert` 5.1.0, `-DXASSERT_DISABLE_ASSERTIONS_RX=1` disables ordinary
checks for this unit; `NDEBUG` does not. Ordinary and timing assertions have
independent controls. See **Controlling assertions** in the library guide for
the selected version. Choose release settings deliberately and check the cost
of retained checks and diagnostics on time- or memory-constrained builds.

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
