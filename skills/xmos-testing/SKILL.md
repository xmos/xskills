---
name: xmos-testing
description: Use when writing, extending or reviewing tests for XMOS software -- C unit tests with lib_unity, Python/pytest simulator (Pyxsim) and hardware (Pyxrun) runners and testbenches with test_support, diagnosing Pyxsim import errors or simulator timeouts, launching xrun/xsim or on-demand CMake builds from a Python test, choosing between host, simulator and hardware testing, defining pass/fail criteria for concurrent or indefinitely-running code, or testing timing and numerical behaviour.
---

# Writing tests for XMOS software

To find and run a repository's existing tests, see
[test workflow discovery](../xmos-project-structure/SKILL.md#identify-the-test-workflow-before-running-tests).
This skill covers designing and writing them.

## Use the XMOS test infrastructure

When maintaining a repository, follow its existing framework, fixtures and dependency versions;
do not migrate established tests unnecessarily. For new tests:

- **[`lib_unity`](https://github.com/xmos/lib_unity)** — C unit tests. It adapts the Unity
  framework for XCommon CMake: add it to `APP_DEPENDENT_MODULES` and write tests with Unity's
  assertions (`TEST_ASSERT_*`), optionally using its fixture extras (`TEST_GROUP`/`RUN_TEST_CASE`).
  Its `LIB_UNITY_AUTO_TEST_RUNNER` option generates a runner per build configuration (one `test_*`
  source per configuration; requires Ruby).
  Use `TEST_ASSERT_*` for test verdicts so they are independent of
  [application assertion settings](../xmos-embedded-c-practices/SKILL.md#assertions-and-runtime-validation).
- **[`test_support`](https://github.com/xmos/test_support)** — Python/pytest infrastructure for
  simulation and hardware execution. `Pyxsim` runs `xsim` from pytest, drives and samples simulated
  ports through simulator threads (`Pyxsim.SimThread`), compares output against expected lines or
  files, reads XE metadata and processes trace-based coverage; `Pyxrun` runs or flashes built
  applications on a board using the same output checkers, with continuous capture, deadlines and
  target recovery.

They are complementary: target code built with `lib_unity` or ordinary applications can be run and
checked by pytest using `test_support`. Pin the versions used (for `test_support`, in the test
`requirements.txt`) and run Python tooling in a virtual environment. Consult the selected
versions' README, documentation and `examples/` for setup and APIs rather than guessing them; the
`lib_unity` `examples/` and an existing library's `tests/` directory are good templates.

**Prefer running `test_support` (`Pyxsim` and `Pyxrun`) tests through pytest**, using the
repository's fixtures and configuration, and select a specific test file, test or parametrised case
where possible (for example `python -m pytest tests/test_example.py -v`). Use a standalone script
only when the repository documents it as the intended entry point.

## Run applications from pytest with the shared runners

Use `Pyxsim.run()` and `Pyxrun.run()` from `test_support` for new Python test workflows.
They run a built `.xe` in the simulator or on a board and can check its stdout with the same
tester. For a new dependency, pin a [released tag](https://github.com/xmos/test_support/releases)
that provides the runner you need.

| Need | Use |
|---|---|
| Run in `xsim` and compare output | `Pyxsim.run(xe, tester, capfd=capfd)` |
| Run on a board until exit and compare output | `Pyxrun.run(xe, tester, adapter_id=..., timeout=...)` |
| An application that reports a result and keeps running | `Pyxrun.run(..., until=<substring, regex or predicate>)` |
| Suppress stdout replay on large/benchmark output | `Pyxrun.run(..., echo=False, log_path=...)` |
| Multi-step interactions, an xSCOPE server (`xscope_app`), or flashing | `Pyxrun.Session` as a context manager |
| Build the XCommon CMake target for `xe` on demand | `Pyxsim.build(xe)` / `Pyxrun.build(xe)` (same function; raises `BuildError`) |
| Runtime arguments without rebuilding (e.g. a seed) | `appargs=[...]`; build with `-fcmdline-buffer-bytes=N` large enough for the full `.xe` path (`argv[0]`) plus arguments, or startup traps |

- Prefer the shared runners over custom `subprocess` wrappers. `Pyxrun` drains output continuously,
  enforces deadlines and attempts to halt the target with `xgdb` on teardown. For an attached
  session, host process cleanup stops `xrun` and its helpers on POSIX; on Windows it stops only
  `xrun`.
- In pytest, use `assert Pyxsim.run(...)` or `assert Pyxrun.run(...)`. A runner can return `False`
  on failure, but `AssertiveComparisonTester` raises `AssertionError` on a mismatch, and errors
  such as invalid configuration or launch failures can propagate. Without a tester, `True` shows
  that the application ran, not that it is correct. `Pyxsim.run()` requires pytest's `capfd`
  fixture when given a tester; `Pyxrun.run()` captures output directly and does not take `capfd`.
- `Pyxrun.run()` defaults to `attach="xscope"`; set `xscope_io_only=True` only when no host-file
  system calls are used, or `attach="io"` as a JTAG fallback.
- Neither runner builds, configures CMake or reserves hardware. `build()` requires an
  already-configured build directory; pass `adapter_id` from a board reservation the test holds.
- Activate the XTC Tools environment before importing `Pyxsim` or `Pyxrun` (imports load XSI
  eagerly).
- Check the pinned `test_support` version or commit first. If it predates the shared runners,
  follow the existing test workflow and propose an upgrade when the new work would benefit.
  Get approval before changing an existing pin. When reviewing a custom `xrun` or `xsim`
  wrapper, point out the shared runner as a migration option.
- Existing `Pyxsim.run_on_simulator()` (build-and-run) calls are still supported.
  `Pyxsim.run_on_simulator_()` is deprecated in favour of `Pyxsim.run()`.

In the pinned `test_support` revision, see the "Usage" and "Hardware Running" sections of
`doc/rst/test_support.rst` for arguments, completion rules, logs and failure types. The
[`lib_logging` migration](https://github.com/xmos/lib_logging/pull/102) shows a parametrised
simulator test that checks each application against its `.expect` file.

## Troubleshoot Pyxsim

1. **Tools missing or from the wrong installation.** In the shell running pytest, check that
   `XMOS_TOOL_PATH` points to the intended installation and that `xsim` resolves to its
   executable. If either check fails, [activate those tools](../xmos-environment-setup/SKILL.md)
   in that shell.
2. **Import fails.** Run `python -c "import Pyxsim"` with the test virtual environment. If
   Python cannot find `Pyxsim`, check the project's `test_support` installation. For an XSI
   loader error, check that the library named in the error exists and that `XCC_EXEC_PREFIX`
   and `XMOS_TOOL_PATH`, when set, refer to the same tool installation.
3. **Import succeeds, but simulation times out.** Run one known-good, finite application
   through `Pyxsim.run()` with a short timeout on the same toolchain. If that passes, check
   the failing test's termination condition and what events its simulator threads are waiting
   for. On the bob toolchain (VX tools without `xcc`), simulations can hang even after XSI
   loads; keep the bob CI leg build-only when migrating to Pyxsim
   ([test_support #83](https://github.com/xmos/test_support/issues/83)).

## Python testbenches for hardware interfaces

Pyxsim lets Python drive and sample the simulated XCORE's I/O, so a test can model the external
device on the other side of an interface. This is especially useful when implementing hardware
interfaces: the testbench can deliberately produce timing boundaries, unusual sequences and error
conditions that rarely occur on real hardware, and check the application's response.

- The Python testbench controls the simulator, advancing it through XSI.
- **Simulator threads** (`Pyxsim.SimThread`) describe stimulus and checks. They yield until a time
  or I/O condition is met (for example `wait_for_port_pins_change()`, `wait_until()`) and drive or
  sample pins through `self.xsi`, rather than advancing the simulator themselves.
- **Plugins** registered with the simulator receive a `clock(xsi)` callback each time it advances.

In the pinned [`test_support`](https://github.com/xmos/test_support) revision, start with
`examples/pyxsim/example_pyxsim.py`: `ExampleSimThread.run()` waits for a port transition,
samples another port and drives its new value. For your own test, add a check for the expected
response within a defined bound. See `Pyxsim/pyxsim.py` for plugin and simulator-thread scheduling.

When modelling shared or open-drain lines, read the guide's XSI port-sampling warning and use its
resolved bus model.

## Choose where each test runs

| Level | Use for |
|---|---|
| Host (native build or Python) | Portable logic, reference models and numerical comparison |
| Simulator (`xsim`, `Pyxsim`) | XCORE APIs, resources, threads and channels; protocols driven through simulated ports |
| Hardware (`xrun`, `Pyxrun`) | Physical peripherals, real timing and end-to-end behaviour |

Simulator wall-clock time is not target time, and unmodelled peripherals are not validated by
simulation; see [`xmos-run-and-simulate`](../xmos-run-and-simulate/SKILL.md). Keep simulator tests
small, since simulation is much slower than hardware.

For a native test, compile the same portable C sources used by the application with a
host compiler. Stub at the hardware boundary (for example, a display's pixel-write
function), keeping stub headers on the host test's include path only. Exercise layout
or protocol logic with fixed inputs and assert the result; a renderer can also save a
frame for inspection. Use a target test for the XC interface and a board test for the
physical peripheral.

For internal Jenkins jobs using `withXTAG`, check that the project's pinned `xtagctl`
is available on the job's `PATH` before reservation. Pass the reserved adapter ID
to the hardware test rather than selecting the first attached board. This setup
requires access to XMOS internal tooling; keep it out of public test requirements.

## Make results observable and bounded

- Define explicit pass/fail criteria: assertions, an expected-output comparison or checked state. A
  successful build, silence, or reaching a cycle limit is not a pass.
- Bound every run (for example `--max-cycles` plus a process timeout in simulation, or `timeout=`
  on hardware) and make finite tests terminate. For code that normally runs indefinitely, check a
  defined observation within the bound (such as `Pyxrun.run(..., until=...)` or
  `Session.wait_for_output(...)`) rather than waiting for exit.
- For concurrent code, start every channel peer and fixture the test depends on, so a missing
  participant shows up as a failure rather than a hang.

## Choose meaningful cases

Test behaviour, not the implementation: boundaries, invalid inputs, protocol sequences, error
handling and resource cleanup where relevant. Parametrise across configurations the code supports
(for example architectures or speeds, as `pytest.mark.parametrize` is used in existing libraries).
For numerical code, compare against a reference within a stated error bound; see
[`xmos-numeric-programming`](../xmos-numeric-programming/SKILL.md).

Keep functional and timing tests separate. A timing test must state the clock configuration, the
other threads running and the measurement method; see
[`xmos-debugging-profiling`](../xmos-debugging-profiling/SKILL.md) for hardware-timer measurement
and [`xmos-clock-domains`](../xmos-clock-domains/SKILL.md) for the reference clock.

Record the target, toolchain and dependency versions a test was verified with.
