---
name: xmos-timing-analysis
description: Use when checking worst-case execution time statically with the XMOS Timing Analyser (XTA), adding timing requirements to code (#pragma xta endpoint/loop/command in XC, .xtaendpoint/.xtaloop/.xtacommand in C), checking whether the installed toolchain has XTA at all, making xcc check timing at link time (-Wtiming, -Werror=timing), or reading XTA results such as "Pass with N unknowns", "Fail (timing violation)" or "Fail (missing loop iterations)".
---

# Static timing analysis with XTA

The XMOS Timing Analyser (XTA) works out the worst-case time of code paths in a built `.xe`
from its instructions, without running it, and checks them against stated requirements. A
requirement can be stored in the executable, so a build can fail if the code is too slow.

The [XMOS Timing Analyzer Manual](https://www.xmos.com/documentation/XM-001727-PC/html/page0.html)
was written for xTIMEcomposer 14.x. It is the reference for XTA's commands, pragmas and
workflows (see its "Commands" and "Pragmas" pages). A few command names have changed since, so
check the `xta` in use with `xta -help <command>` (for example `xta -help config`).

## First: check that the toolchain has XTA

Not every toolchain includes XTA. Check before writing any annotations or promising a timing
result. With the XTC Tools environment active (see
[`xmos-environment-setup`](../xmos-environment-setup/SKILL.md)):

1. **Is `xta` installed?** Run `command -v xta` (or `Get-Command xta` in PowerShell). Look for
   `xta` and `xta.jar` in the toolchain's `bin` directory, next to `xcc`.
2. **Does `xcc` run it?** Read the `-Wtiming` line of `xcc --help`:
   - `Provided for backwards compatibility. No effect`: this `xcc` never runs XTA. If `xta` is
     installed separately, run it yourself after linking (see below).
   - Any other description: `xcc` can run XTA after linking. In current XTC Tools the check
     is opt-in: `xcc` runs XTA only with `-Wtiming` or `-Werror=timing`, or when a `.xta`
     script is on the command line. Annotations alone change nothing, so a build passes
     without checking timing unless one of these is given. xTIMEcomposer 14.x ran it by default
     ("Enable xta timing constraint checks [enabled]").
3. **Does it support the target?** Build the program, then load it:
   `xta --console-basic -load app.xe -print summary -exit`. An XTA that predates the target's
   architecture fails to load the executable (for example
   `xta: error: no executable loaded`). xTIMEcomposer 14.x includes XTA, but it predates XS3
   and cannot load XCORE.AI executables.

XTA is a Java program and needs a Java runtime on the `PATH`.

If XTA is not installed or cannot load the target, say so. Don't add annotations the user
can't check, and don't present estimates as XTA results. Measure instead: cycle counts in
`xsim`, or a hardware timer on the device (see
[`xmos-debugging-profiling`](../xmos-debugging-profiling/SKILL.md) and
[`xmos-performance-optimisation`](../xmos-performance-optimisation/SKILL.md)).

## Annotating the code

XTA needs to know what to time, how often loops run, and what the limit is. Each point is
named, and the names are what XTA commands refer to. Names can't contain spaces.

### XC

```c
int sum(int k) {
  int s = 0;
  #pragma xta loop (64)               // before the loop: it runs at most 64 times
  for (int i = 0; i < k; i++) { s += a[i]; }
  return s;
}

void work(void) {
  #pragma xta endpoint "start"        // placed on the next input or output statement
  p <: 0;
  r = sum(n);
  #pragma xta endpoint "stop"
  p <: r;
}

#pragma xta command "analyze endpoints start stop"
#pragma xta command "set required - 10 us"
```

`#pragma xta label "name"` names a statement for commands to refer to, and `#pragma xta call
"name"` names a call site.

Put `#pragma xta loop` immediately before the loop. Inside the loop body it is silently
ignored.

An XC endpoint attaches to the next port or channel input or output. A timer read (`t :> x`)
doesn't count, because it compiles to `gettime`. If nothing suitable follows, the compiler drops
the endpoint and a route that uses it finds nothing to time. Check with `-list endpoints`. To
time from a timer read, put the endpoint on a nearby port operation, or annotate the code in C.

Write `#pragma xta command` lines directly in the `.xc` file, not in a header and not through
`_Pragma(...)` macros. In XTC 15.3.1 the XC compiler records the wrong source file for commands
written either way. Once enough headers or macro expansions come before them, it crashes with
`internal compiler error ... ppfile >=0 && ppfile < MAX_UNIQUE_INCL_PATHS`. Through `_Pragma`,
10 to 20 commands are enough in a file with a few `#include`s. The other XTA pragmas are not
affected. The compiler supplies loop bounds it can work out only when
optimising (`-O1` or above).

### C

The C compiler ignores `#pragma xta`; the manual documents the pragmas for XC only. Use the
assembler's XTA directives through inline assembly instead. The manual describes these
directives as intended for the compiler, but they work from C: these macros have been checked
with XTC 15.3.1 on XS3. They record the address where they appear, so the optimiser can't move code
past them. These macros wrap them.

Put the macros in a header in the project rather than relying on one from the toolchain. They
build with XTC Tools that don't include XTA (checked with 15.2.1 and 15.3.0). An executable
built that way can still be checked later with a toolchain that has XTA. Off the xcore, for
example in a host unit-test build, they expand to nothing.

```c
#if defined(__xcore__) && !defined(__XC__)
#define XTA_STR_(x) #x
#define XTA_STR(x) XTA_STR_(x)
#define XTA_POINT_(directive, name) \
    __asm__ __volatile__("\t." directive " \"" name "\",\"\",\"" __FILE__ "\"," \
                         XTA_STR(__LINE__) "\n");
#define XTA_ENDPOINT(name) XTA_POINT_("xtaendpoint", XTA_STR(name))
#define XTA_LABEL(name)    XTA_POINT_("xtalabel", XTA_STR(name))
/* Inside a loop body: the loop runs at most `count` times each time it is entered. */
#define XTA_LOOP(name, count) \
    XTA_LABEL(name) __asm__ __volatile__("\t.xtaloop " XTA_STR(count) "\n");
/* At file scope: a command that XTA runs when it loads the program. */
#define XTA_COMMAND(cmd) \
    __asm__("\t.xtacommand \"" cmd "\",\"\",\"" __FILE__ "\"," XTA_STR(__LINE__) "\n");
#else
#define XTA_ENDPOINT(name)
#define XTA_LABEL(name)
#define XTA_LOOP(name, count)
#define XTA_COMMAND(cmd)
#endif
```

```c
__attribute__((noinline))
int32_t dot(const int32_t *a, const int32_t *b, int n) {
  int32_t sum = 0;
  for (int i = 0; i < n; i++) {
    XTA_LOOP(dot_samples, 64)
    sum += a[i] * b[i];
  }
  return sum;
}

XTA_COMMAND("analyze function dot")
XTA_COMMAND("set required - 5 us")
```

Write the macros without a trailing semicolon. If an annotated function is inlined or
unrolled, its annotations are copied and XTA analyses every copy. In C, use
`__attribute__((noinline))` to keep one copy. XC doesn't support that attribute: it warns
(`unrecognized attribute`) and ignores it. The inline assembly can also prevent instruction
pairing at that point in dual-issue code.

### Commands

Commands run when XTA loads the executable. Put each `set required` straight after the
`analyze` it applies to. Within a file they run in order, but the order between files is not
defined. The most common ones:

| Command | Effect |
|---|---|
| `analyze endpoints <from> <to>` | Time every path between two endpoints. |
| `analyze function <name>` | Time a whole function. |
| `set required - <value> <unit>` | Set the requirement for the route just analysed (`-`). Units are `ns`, `us`, `ms`, `cycles` (task cycles, independent of the clock), and `MHz`/`KHz`/`Hz`. |
| `add loop <label> <count>` | Give a loop bound for the loop named by a label. |
| `config tasks tile[<n>] <count>` | Set how many tasks share the tile, which sets each task's speed. Older manuals call this `config cores`. |
| `config highprioritytasks tile[<n>] <count>`, `config taskpriority <low\|high>` | For a tile with high-priority tasks (`set_core_high_priority_on()`): how many there are, and which priority the analysis is for. |

A frequency in `set required` means "this route must run this often", so
`set required - 150 MHz` is a 6.7 ns requirement. It is not a minimum core clock. The core
clock is reported as **Min Core Frequency** in the results.

Give every analysed route a requirement. A route without one is reported as
`No Timing Specified`, and `-exit` then fails.

XTA times each task by how many tasks share the tile. By default it uses the worst case the
compiler recorded, or 8 if there isn't one. Set it explicitly when the real count is known.
Count every task that can be issuing at the same time. A task in fast mode
(`set_core_fast_mode_on()`) keeps its slot even while it waits, so count it as running.
Priorities are not recorded in the executable, so set them if the tile uses them. High-priority
tasks run first, but at least one low-priority task runs in every round of the pipeline. With
five or fewer tasks, priority makes no difference.

## Running the check

**With `xcc`**, if its help documents `-Wtiming` (step 2 above). The check is opt-in, so add
one of these flags:

```sh
# Report timing problems as warnings
xcc app.xc -target=XK-EVK-XU316 -O2 -Wtiming -o app.xe
# Fail the build on a violation or a missing loop bound, but accept a pass with unknowns
xcc app.xc -target=XK-EVK-XU316 -O2 -Werror=timing -Wno-error=timing-syntax -o app.xe
```

With `-Wtiming` alone, a failed requirement is only a warning and `xcc` still exits 0.
`-Werror=timing` makes `xcc` exit non-zero and leave no `.xe`. On its own it also turns every
XTA warning into an error, including a pass with unknowns, so any route timed through port I/O
fails. Add `-Wno-error=timing-syntax` to fail only on violations and missing loop bounds. XTA
still prints `warning:` in that case, but the exit status shows the failure. `-Wno-timing`
turns the check off.

Many existing builds pass `-Wno-timing`, so remove that from a build where timing should be
checked. In a build shared with toolchains that lack XTA, add the timing flags only where XTA
is installed. For XCommon CMake, before the application is registered:

```cmake
find_program(XTA_PROGRAM xta)
if(XTA_PROGRAM)
    get_filename_component(XTA_DIR "${XTA_PROGRAM}" DIRECTORY)
    if(EXISTS "${XTA_DIR}/xta.jar")
        list(APPEND APP_COMPILER_FLAGS -Werror=timing -Wno-error=timing-syntax)
    endif()
endif()
```

XCommon CMake passes `APP_COMPILER_FLAGS` to the link step as well, which is where XTA runs.
An `xcc` whose help calls `-Wtiming` "No effect" accepts these flags and ignores them. `-Wx,<options>` and `-Xxta <option>` pass options to
XTA, and a `.xta` script file on the command line is passed to it as well.

**Directly**, which works whatever `xcc` supports:

```sh
xta --console-basic -load app.xe -print summary -exit
xta --console-basic -load app.xe -source extra.xta -print summary -exit   # also run a script
```

`-exit` makes `xta` exit 1 if a route fails, has no requirement, or the file doesn't load.
Check the exit status as well as the text. For more detail on one route, add
`-print routeinfo <n>`, `-print structure <n>` or `-print asm <n>`. The launcher gives Java
256 MB of memory, which can be too little for a whole multi-tile application. If XTA reports
`out of memory (heap)` or runs very slowly, raise it with `xta --jvm-heap-size=2g ...`, or
exclude paths you don't need.

A Java exception or `AssertionError` from `xta` is a bug in XTA, not a timing result. Report it
with the `.xe`, and don't treat the route as passing.

## Reading the results

```text
Route(0) endpoints: start to stop
    Pass with 1 unknown, Num Paths: 2, Slack: 6.7 us, Required: 10.0 us, Worst: 3.3 us, Min Core Frequency: 198 MHz
```

- **Worst** is the slowest path. **Slack** is how much of the requirement is left over.
  **Min Core Frequency** is the lowest core clock at which the requirement is still met.
- **`Fail (timing violation)`**: the worst case exceeds the requirement. Speed the code up, or
  revisit the requirement or the task count.
- **`Fail (missing loop iterations)`**: a loop on the route has no bound and the compiler
  couldn't work one out, so the result means nothing. Add a loop bound; don't remove the
  requirement.
- **`with N unknowns`**: the route contains instructions whose time XTA can't know, such as
  port and channel input/output, `syncr` and event waits, which take as long as the other side
  makes them. A pass with unknowns covers only the computation, not the waiting. Say so when
  reporting it, and check the I/O timing separately (see
  [`xmos-real-time-programming`](../xmos-real-time-programming/SKILL.md)).
- **`Unresolved`**: an indirect branch or call (for example through a function pointer) whose
  targets XTA doesn't know.
- **`Infinite`**: the route contains a loop that never ends, such as `while (1)`. Time one
  iteration instead: use the same endpoint as start and end, or `analyze loop`.

## Dealing with unknowns

Run `-list unknowns <route>` to see which instructions are unknown. Then, if the information
is known, supply it rather than ignoring the warning:

| Command | Use |
|---|---|
| `set instructiontime <route> <endpoint> <time> <unit>` | Give a worst-case time to the instruction at an endpoint, such as a port input whose waiting time is known from the protocol. `add instructiontime` applies it to every route. |
| `add functiontime <function> <time> <unit>`, `add pathtime <from> <to> <time> <unit>` | Replace the analysis of a function or path with a known time. Unknowns inside it are then ignored. |
| `add branch <from> <to>...` | Give the targets of an indirect branch. |
| `add exclusion <reference>` | Leave a path out, for example an error path that isn't time-critical. When timing round a `while (1)` loop, a rarely taken exit (such as a reconfiguration `return`) brings the loop outside it into the route, giving `missing loop iterations`. Label that exit with `#pragma xta label` and exclude it. |

Each one is an assumption that XTA doesn't check. Keep them next to the code they describe, and
state them when reporting a result.

## Limits

XTA gives a bound under its timing model, not a measurement. It takes the slower side of every
branch, and it assumes the instruction buffer is in its worst state at the start of loops. Its
model of contention between tasks sharing the divider is incomplete. Check critical margins on
hardware, as with any timing claim (see
[`xmos-run-and-simulate`](../xmos-run-and-simulate/SKILL.md)).

XTA times one task at a time, and both endpoints of a route must be on the same tile.
Recursion is not supported. XTA can't follow indirect branches or calls without help (see
`add branch` above).
