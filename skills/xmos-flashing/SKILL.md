---
name: xmos-flashing
description: Use when writing a built .xe to an XMOS board's non-volatile flash with xflash, choosing between xrun (temporary, RAM-only) and xflash (persistent, boots standalone without a host attached), creating factory/upgrade flash images, storing application data in flash at run time (boot partition vs data partition, --boot-partition-size, --data, libquadflash or libflash fl_* data-partition calls, fl_getDataPartitionSize() returning 0), or diagnosing xflash errors (no flash device found, JTAG vs xSCOPE programming, interactive confirmation prompts). Covers XTC Tools 15.3.1 xflash.
---

# Flashing XMOS applications with `xflash`

Requires the XTC Tools environment active (see
[`xmos-environment-setup`](../xmos-environment-setup/SKILL.md)) and a built `.xe` file (see
[`xmos-build-system`](../xmos-build-system/SKILL.md)).

## `xflash` vs `xrun`/`xsim`

- **`xrun`** (see [`xmos-run-and-simulate`](../xmos-run-and-simulate/SKILL.md)) loads a program into
  the device's **RAM** over JTAG and runs it — nothing persists once the device is reset/powered
  off, and a host + debug adapter must remain available for `--io`/`--xscope` I/O.
- **`xflash`** writes a program into the device's **non-volatile flash**, so it boots and runs
  standalone the next time the device is reset/powered on, with no host or debug adapter attached.
  Use this for anything that needs to run independently of a development machine (production
  firmware, a demo left running unattended, testing real boot behavior).

## Basic usage

```sh
xflash a.xe
```

This converts `a.xe` into the XTC flash image format, generates a matching flash loader for the
target's flash device, transfers both to the target over JTAG (via `xgdb` machinery under the
hood), programs the flash, then resets the device — which then boots from flash on its own via the
boot-source pins (ROM chain-loads the flash loader, which chain-loads the application).

By default `xflash` will prompt for interactive confirmation before programming; pass `--force`/
`-f` to skip this (e.g. in a script/CI job).

## Factory and upgrade images

For applications that support field upgrades, the flash can hold one **factory** image plus one or
more **upgrade** images, each with its own version number; the flash loader boots whichever valid
image has the highest version:

```sh
xflash --factory a.xe --upgrade 1 a_v2.xe --upgrade 2 a_v3.xe
```

- `--factory <xe-file> [size]` — at most one; `size` pads the space reserved for it (e.g. `256k`).
- `--upgrade <id> <xe-file> [size]` — `id` must be a unique number greater than 0; multiple
  `--upgrade` entries are inserted in the order given.
- For an upgrade-only image written with `--upgrade` and `-o`, set
  [`--factory-version`](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/cmd-line-tools/xflash-manual/xflash-manual.html#cmdoption-xflash-factory-version)
  to the tools release master version used to build the installed factory image. Without it,
  `xflash` reports `F03119`.
- `--boot-partition-size <n>` overrides the default (whole-device) boot partition size; see
  [Boot and data partitions](#boot-and-data-partitions).

## Boot and data partitions

An application can boot from flash and store persistent data on the same device.
The **data partition** follows the **boot partition** (loader, factory image and
upgrade images). See the layout in the
[flash tutorial](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tutorials/design-with-flash/flash.html)
before choosing a boundary.

<!-- Maintainer follow-up (XTC documentation PR 74):
The 15.3.1 tutorial lacks a worked storage example. Once published, link directly
to the example and drop the command below. -->

- If `fl_getDataPartitionSize()` returns zero, check how the factory image was
  programmed. The default boot partition fills the device, and a boundary that
  is not a sector address is ignored when the application connects. Reserve
  space with
  [`--boot-partition-size`](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/cmd-line-tools/xflash-manual/xflash-manual.html#cmdoption-xflash-boot-partition-size).
  Choose a sector-aligned byte count that fits all planned boot images. Use
  decimal or hexadecimal without a `k` suffix; don't rely on automatic rounding.

  ```sh
  xflash --factory a.xe --boot-partition-size 0x100000   # example: 1 MiB for boot
  ```

- To initialise the partition, add
  [`--data data.bin`](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/cmd-line-tools/xflash-manual/xflash-manual.html#cmdoption-xflash-data)
  to the factory command. **`--data` alone can overwrite the loader**: it does
  not discover the existing partition boundary.
- [Back up first](#raw-flash-readwriteerase). Replacing the factory image with
  the same sector-aligned `--boot-partition-size` and no `--data` leaves the
  data partition intact. Changing the boundary does not move existing data.

<!-- Maintainer follow-up (XTC documentation PR 75):
The 15.3.1 XFLASH manual omits the raw write offset and reprogramming details
and overstates automatic rounding. Once the published manual covers these,
replace the option details above with a link and keep the overwrite warning. -->

<!-- Maintainer follow-up (xflash issue 79):
XFLASH 15.3.1 silently ignores a trailing k on the boot partition size.
Check the parser in the project's XTC Tools release before dropping the suffix warning. -->

### Using the data partition from the application

Use the data partition functions in
[libquadflash](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/libraries/libquadflash-api/libquadflash-api.html#data-partition-functions)
(`quadflash.h`, `-lquadflash`) for Quad SPI or
[libflash](https://www.xmos.com/documentation/XM-014363-PC/html/tools-guide/tools-ref/libraries/libflash-api/libflash-api.html#data-partition-functions)
(`flash.h`, `-lflash`) for SPI. Avoid raw device writes via `quadflashlib.h`
or `flashlib.h`: they can overwrite boot images.

- Connect on the tile owning the flash ports named in the XN file. From another
  tile, [send requests over a channel](../xmos-multi-tile-architecture/SKILL.md).
- Check the whole requested range against `fl_getDataPartitionSize()` yourself,
  as well as the return values. A zero return does not prove the range was
  valid: in 15.3.1, libquadflash's `fl_readData()` and `fl_writeData()` report
  success for a range that runs past the end of flash. Offsets, pages and
  sectors are relative to the data partition.
- `fl_writeDataPage()` programs a page **without erasing**. Erase the sector
  with `fl_eraseDataSector()` before programming its pages. Some devices allow
  a second write that only clears more bits; check the flash datasheet before
  relying on this.
- To update bytes while preserving the rest of a sector, use `fl_writeData()`
  with a static scratch buffer. Reject a `fl_getWriteScratchSize()` result that
  is zero or larger than the buffer. `fl_writeData()` erases and rewrites
  affected sectors. If power loss matters, keep a valid copy in a separate
  sector until the replacement has been verified.

<!-- Maintainer follow-up (XTC documentation PR 73):
The 15.3.1 API references omit the page erase prerequisite and do not explain
the zero-size result. Once the published references cover both, keep the API
choice and link to the details instead. -->

<!-- Maintainer follow-up (tools_xcore_libs issue 40):
In 15.3.1, libquadflash's fl_getWriteScratchSize() returns UINT_MAX instead of
zero for an invalid starting sector. Keep the buffer-size check and verify the
fix in the project's XTC Tools release before relying on zero alone. -->

## Selecting the target device

Same adapter-selection model as `xrun`/`xgdb`:

```sh
xflash --list-devices          # or -l: list connected adapters + devices, same as xrun --list-devices
xflash --id <id> a.xe          # select by the ID shown in --list-devices
xflash --adapter-id <serial> a.xe   # select by adapter serial number
```

`xflash` needs to know the flash device's properties (page/sector size, capacity). If not given
explicitly as attributes on the flash device in the target's XN file, `xflash` runs a "device
inquirer" program on the target to detect them automatically (via SFDP) — this requires a working
JTAG connection to the target, same as `xrun`.

## JTAG vs xSCOPE for programming speed

- **`--force-jtag`** (default): programs over JTAG only. Slower, but the most broadly compatible.
- **`--force-xscope`**: uses the faster xSCOPE link instead — significantly quicker flashing, but
  more prone to signal-integrity issues on some hardware, so prefer JTAG unless flash programming
  time specifically matters (e.g. in a production test fixture).

## Producing a flash image without programming

```sh
xflash a.xe -o output.bin      # write the generated flash image to a file instead of programming
xflash a.xe --make-exec prog.xe   # produce an .xe that performs the flash operation when run
```

`--make-exec` is useful for deploying flashing itself as a step runnable later via `xrun` (e.g. a
factory-programming station that doesn't have the original build environment).

## Raw flash read/write/erase

For backing up flash contents or writing an externally-generated image, `xflash` also exposes
generic operations that skip the XE→flash-image conversion (a target XN file is still required, to
know which ports talk to the SPI flash device):

```sh
xflash --target-file target.xn --erase-all
xflash --target-file target.xn --read-all -o backup.bin
xflash --target-file target.xn --write-all image.bin
```

## Other useful options

- `--no-verify-on-write` — skip the default read-back verification of each page after writing
  (slightly faster, less safe).
- `--no-reset-on-write` — leave the device halted/unreset after programming instead of resetting it
  into the newly-flashed application.
- `--analyze <file>` — inspect/print the structure of an existing flash binary or a raw flash dump,
  useful when debugging a boot failure.
- `--jtag-speed <n>` — same JTAG clock divider convention as `xrun`/`xgdb` (`25/(n+2)` MHz).

## Troubleshooting

Since `xflash` connects to the target the same way `xrun`/`xgdb` do, the same connection-error
signatures apply (`No available XTAGs`, `No XMOS devices found in JTAG chain`, etc.) — see
[`xmos-run-and-simulate`](../xmos-run-and-simulate/SKILL.md)'s troubleshooting table and confirm
with `xflash --list-devices`/`xrun --list-devices` first. A flash-specific failure to watch for is
the device inquirer being unable to identify the flash device — check the flash device's attributes
in the XN file, or pass `--noinq` and specify them explicitly if auto-detection isn't working.
