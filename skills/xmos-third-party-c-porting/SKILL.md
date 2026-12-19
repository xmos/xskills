---
name: xmos-third-party-c-porting
description: Use when bringing a third-party C library or SDK to XCORE, cross-compiling generated sources, replacing foreign inline assembly, adapting platform hooks or allocator alignment, or diagnosing its indirect-call stack analysis and tile memory use.
---

# Porting third-party C to XCORE

## Establish a small build first

1. Pin the upstream revision and record enabled features, prerequisites and generated inputs.
   Keep XCORE-specific changes reviewable against that revision. Preserve upstream notices.
2. Start with a minimal wrapper and one target application. Inspect the upstream build to find
   source lists, generated headers/tables and platform/compiler defines. If it runs generators,
   run them on the host and make their inputs and outputs explicit in the build; do not try to
   execute a target-built generator during configuration. Check the build from a clean sandbox.
3. Enable an upstream portable C path before attempting to adapt inline assembly for another
   processor or compiler. If XS3 assembly is necessary, check the
   [XTC inline assembly guide](https://www.xmos.com/documentation/XM-014363-PC/html/prog-guide/prog-ref/inline-assembly/inline-assembly.html)
   for constraints and clobbers and compare results with the portable implementation.
4. Keep platform hooks (e.g. time, I/O and allocation) at the wrapper boundary. Use the
   project's static-memory policy. If an approved library allocator uses a caller-provided
   pool, verify alignment of the pool base **and each returned block**, including after headers,
   splitting and reuse. Use the alignment of the types the library stores, not the alignment of
   a byte array. Check aggregate usage and failure handling when more than one instance runs.

## Link and measure on the actual target

- On a linker symbol-type mismatch, try a clean build first. If it persists, compare function
  prototypes, C/C++ linkage and configuration-dependent types across all translation units.
  Include the same public declaration in the caller and the implementation. Check
  [`xmos-c-programming`](../xmos-c-programming/SKILL.md) if either is XC.
- Check the actual call graph of each target task for callback tables, recursion, and assembly
  that affects the stack. For an indirect call, use XTC's `fptrgroup` on the pointer type and
  all possible targets where applicable; see
  [stack calculation](../xmos-c-programming/SKILL.md#stack-size-is-statically-calculated--implications-for-how-you-write-c).
  Include targets enabled by the selected configuration. If a manual stack bound is necessary,
  document what it covers and verify it for that build.
- Compare the [per-tile resource reports](../xmos-build-system/SKILL.md#budget-memory-per-tile)
  before and after integration. Verify upstream self-tests or known-answer tests natively
  where possible, then repeat representative calls on XCORE to exercise the target ABI,
  memory layout and platform hooks.
