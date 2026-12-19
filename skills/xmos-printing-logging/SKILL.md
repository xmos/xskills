---
name: xmos-printing-logging
description: Use when adding XMOS diagnostics or collecting target output, choosing print.h vs lib_logging/debug_printf vs stdio.h/printf, bounding long log strings, configuring debug units, or choosing xSCOPE or JTAG --io for text and host file capture. Covers XTC Tools 15.3.1 printing and host-write transport.
---

# Printing and diagnostic logging

## Choosing a printing API

Choose the API for the output you need, rather than defaulting to full `printf`:

| Need | Use | Why |
|---|---|---|
| Basic string, character or integer printing | `<print.h>`: e.g. `printstrln()`, `printintln()` | Lightweight default for basic printing, with a smaller code footprint and less runtime overhead than full stdio formatting. |
| Configurable diagnostic logging, especially inside library code | `lib_logging`: `<debug_print.h>` and `debug_printf()` | Lightweight formatting plus compile-time enable/disable, including per-debug-unit control, so applications can select which library diagnostics to include. |
| Full `printf` formatting or other standard I/O facilities | `<stdio.h>` | Use when those features are needed; accept their additional code-size and runtime costs. |

For basic output, for example:

```c
#include <print.h>

void report_ready(void)
{
    printstrln("Ready");
}
```

For library diagnostics, put the library's sources in a debug unit; the application then
enables or disables each unit from its compiler flags or an optional `logging_conf.h` header.
See **Debug units** and **Enabling printing** in the
[`lib_logging` guide](https://www.xmos.com/libraries/lib_logging) for the macros, and use the
guide for the version the project selects rather than guessing names.

- `logging_conf.h` needs `lib_logging` 3.6.0 or later; an older version ignores it.
- Keep an existing `debug_conf.h` (the earlier name, still accepted) unless asked to rename it.
- Add `lib_logging` as a dependency using the project's build conventions.
- Keep required functional output separate from diagnostics that may be compiled out, and do
  not put side effects in logging arguments.
- `debug_printf()` supports only a subset of `printf` formatting; check the guide before using
  format specifiers, widths or padding. Bound and null-terminate strings from variable-length
  sources before passing them to `%s`; do not rely on `%.Ns` as a portable truncation mechanism
  for `debug_printf()`. For example, `lib_logging` 3.6.0 defaults `DEBUG_PRINTF_BUFSIZE` to 130
  bytes of scratch space. This is an implementation detail, not a guaranteed safe field length.

See the XTC guide's
[reduced-overhead print functions](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tutorials/working-with-targets/intro.html#reduced-overhead-print-functions)
for the `<print.h>` functions.

## Buffering and concurrent output

Standard I/O streams may buffer output. If output must be written before normal program
termination, explicitly flush it with `fflush(stdout)` and check for errors, or configure stream
buffering with `setvbuf()` before using the stream. Do not assume a newline flushes every stream
or that stopping a simulator or host process flushes target stdio. Choose the printing API for
its features, not as a workaround for a simulator run limit. No API guarantees delivery before
an external stop.

Multiple `<print.h>` calls making up one message can interleave with output from other tasks.
Do not rely on ordering between tasks or assume an arbitrarily long `debug_printf()` message is
one indivisible write; consult the selected implementation's buffering limits. For background
on message fragments, see **Notes** in the
[`lib_logging` guide](https://www.xmos.com/libraries/lib_logging).

## Prefer xSCOPE for host text output

**API choice and transport choice are separate.** Prefer `xrun --xscope a.xe` when the
application is configured for xSCOPE text I/O and the target's xLINK is physically wired
through to the XTAG debugger. An XN entry and software configuration alone are not enough;
a working JTAG connection does not prove that the xSCOPE xLINK is connected.

XMOS development boards usually provide this connection. Very small boards and
production-oriented reference designs may omit it; check the board schematic, debug connector
and cabling rather than assuming it is present. Use `xrun --io a.xe` only as a fallback when
xSCOPE cannot be used. Merely adding `--xscope` to the run command does not configure the
application's text-write path or supply missing hardware wiring.

JTAG host transfers halt all hardware threads on the calling tile. Configured xSCOPE writes
avoid those tile-wide debug halts, but still have instrumentation and bandwidth costs: lossless
mode can stall the transmitting core and lossy mode can drop packets. None of the printing APIs
makes host output non-blocking or safe in a time-critical loop. Do not assume a universal speedup
or guaranteed delivery merely from the API or transport chosen.

See the
[XTC fast-printf guide](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/quick-start/fast-printf.html)
and [xSCOPE reference/FAQ](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/xscope/index.html)
for the selected toolchain's setup and transport limits. Despite the guide's name, configured
text I/O applies to host writes from the lightweight printing APIs as well as `printf`.

### Configure xSCOPE text I/O

Before building or running, activate the XTC Tools environment; see
[`xmos-environment-setup`](../xmos-environment-setup/SKILL.md).

1. Create an xSCOPE config file (for example `text.xscope`):

   ```xml
   <xSCOPEconfig ioMode="basic" enabled="true"></xSCOPEconfig>
   ```

   Use `ioMode="timed"` instead of `"basic"` to add timestamps to output, reducing
   the amount of data that can be buffered.

2. Include this config in the project's build at **both compile and link** time. For direct
   `xcc` invocations, pass it as an input alongside the source files. For XCommon CMake, use
   the project's xSCOPE config integration; see
   [`xmos-build-system`](../xmos-build-system/SKILL.md).

   `xcc -fxscope` alone is not a substitute for text-I/O configuration: per the
   [xcc manual](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/cmd-line-tools/xcc-manual/xcc-manual.html#cmdoption-xcc-fxscope),
   it is equivalent to a config with `ioMode="none"`, enabling xSCOPE and its target library
   without redirecting text writes. Both require an xSCOPE link in the target's XN file.

3. Run on hardware with xSCOPE enabled:

   ```sh
   xrun --xscope a.xe
   ```

Verify the build inputs and the physical xLINK connection to the XTAG rather than inferring the
transport from visible stdout.
The documented xSCOPE `ioMode` accelerates **write** syscalls; other calls such as `read` still
use JTAG. Consult the FAQ before relying on file-I/O semantics.

For simulated text I/O and missing output, see
[Output and buffering in simulator tests](../xmos-run-and-simulate/SKILL.md#output-and-buffering-in-simulator-tests).
For structured or waveform data, see the xSCOPE probes in
[`xmos-debugging-profiling`](../xmos-debugging-profiling/SKILL.md#xscope-data-probes).

## Capture files or bulk data from a board

Choose the transport before adding `fopen()` or `fwrite()` to target code. XTC Tools 15.3.1's
[xSCOPE FAQ](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/xscope/index.html#xscope-faq)
notes that with both xSCOPE I/O and the xSCOPE server active, writes go to the server
without the file descriptor. Timed I/O can also insert timestamps into the data.

For a small host file, use JTAG `--io` with xSCOPE I/O redirection disabled, allowing
for slower transfers and tile halts. For bulk captures, use a supported host capture
path such as [`xscope_fileio`](https://github.com/xmos/xscope_fileio) or structured probes
with a host receiver. Start with a short transfer, then check the expected byte or record
count and contents at the intended rate before relying on the capture for a test.
