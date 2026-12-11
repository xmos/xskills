---
name: xmos-performance-optimisation
description: Use when measuring or improving XCORE.AI application performance, investigating missed deadlines, jitter or low throughput, choosing xgprof, xsim or hardware timing, or checking whether an optimisation works under realistic load.
---

# Performance optimisation on XCORE.AI

Use a profile to find where execution time goes. Use elapsed-time measurements
to check whether the application meets its latency or throughput requirement.

## Set a baseline

1. Define the metric and limit: work per second, time from input to output,
   maximum service time, jitter, or deadline misses. For example, 48 frames at
   48 kHz arrive every 1 ms; the application may have a tighter latency limit.
2. Record the board, clock configuration, tile and thread placement, XTC Tools
   version and build flags. Use the intended optimisation level, retaining debug
   information (`-g`) for source-level profiles.
3. Measure the baseline with repeatable inputs. Include sustained load and the
   concurrent tasks, bursts and I/O that can produce the slowest path.
   If simulator runs are slow, use short inputs that exercise the different hot
   paths. Check their profiles against the full workload, then use the short
   runs to iterate and the full workload to confirm changes.

## Choose the measurement

| Question | Use |
|---|---|
| Where does a hardware thread spend time on a repetitive workload? | Capture samples with `xgdb` and report them with `xgprof`. Sparse samples can miss short or rare paths. |
| Where does a short, repeatable workload spend time in the simulator? | Use `xsim --gprof` and analyse the emitted profiles with `xgprof`. Prefer a workload that exits; set a cycle limit for an indefinite run and check that the partial profile covers the intended work. |
| How long does a known span take? | Read a hardware timer around it. Convert elapsed ticks using the configured reference clock. Keep logging outside the timed span and check instrumentation overhead on short paths. |
| Why is there a gap or a missed deadline? | Time the stages and handoffs on hardware. Use a short trace or a logic analyser where the question involves event order or pin timing. Check both sides of a blocking channel or I/O operation before optimising the waiting task. |

For capture and reporting commands, see
[Sample-based profiling of the target program](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tutorials/working-with-targets/intro.html#sample-based-profiling-of-the-target-program)
(section 4.2.9 of the XTC Tools 15.3 Guide PDF). For simulation, see
[XSIM profiling options](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/cmd-line-tools/xsim-manual/xsim-manual.html#profiling-options).
Match each thread's profile to its tile's application ELF from the exact
`.xe` you profiled. Use a separate directory per run to keep the generated
files distinct.

Profile percentages help rank hotspots; they do not establish a worst-case
time. A function at the top of a thread's profile may be where the thread
is blocked or polling. In simulation, compare its
[per-thread instruction counts (`xsim --stats`)](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/cmd-line-tools/xsim-manual/xsim-manual.html#cmdoption-xsim-stats)
over the same workload. If the thread spends a long time at a wait but
executes few instructions, check the producer or resource it is waiting for.
Simulator wall-clock time is host runtime. For timer and xSCOPE details, see
[`xmos-debugging-profiling`](../xmos-debugging-profiling/SKILL.md).

## Change the measured bottleneck

- **Compute:** Remove redundant work or move it out of the deadline-critical
  path. Consider an algorithm or data layout that needs fewer operations or
  passes before tuning individual instructions. For a hot DSP kernel, check
  [`lib_xcore_math`](https://www.xmos.com/libraries/lib_xcore_math) and
  [`xmos-numeric-programming`](../xmos-numeric-programming/SKILL.md) before
  rewriting it. Use `xobjdump -d` if you need to check what the compiler emitted.
- **Wait or handoff:** Measure where data becomes available and where it is
  consumed. If changing the handoff or adding buffering, check end-to-end
  latency as well as throughput.
- **Tile load:** Logical cores share the tile's execution unit. Check the actual
  runnable threads and scheduling modes under load before moving or splitting a
  task; include communication costs and recheck the other tasks' deadlines.
  See [`xmos-xs3-architecture`](../xmos-xs3-architecture/SKILL.md) and
  [`xmos-real-time-programming`](../xmos-real-time-programming/SKILL.md).

## Verify the change

Change one thing at a time and repeat the baseline with the same measurement
setup. Code placement can change when you rebuild, so if a gain is marginal,
time the affected kernel separately and confirm the end-to-end result in the
intended build.

Check output correctness, deadline misses, the maximum observed latency and
relevant resource use alongside the main metric. Validate real peripheral
timing and end-to-end behaviour on the target board. Report before and after
values, the workload, and whether the evidence came from simulation or
hardware.
