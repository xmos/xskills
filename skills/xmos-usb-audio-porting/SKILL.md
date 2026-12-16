---
name: xmos-usb-audio-porting
description: Use when porting XMOS USB Audio (sw_usb_audio or lib_xua) to a custom board, selecting a USB Audio reference application or template, or bringing up USB enumeration and audio on new hardware. Covers XN target and port mapping, USB and audio tile placement, codec I²C and audio hardware callbacks, MCLK and I²S/TDM, VBUS and USB IDs, and hardware validation.
---

# Porting XMOS USB Audio

Use the USB Audio User Guide for the selected `sw_usb_audio` release. For
releases such as v9.2.0, see [A typical USB Audio application](https://www.xmos.com/documentation/XM-008854-UG/html/doc/rst/prog_app_tutorial.html)
for the application layout and hardware hooks, and [Adding custom code](https://www.xmos.com/documentation/XM-008854-UG/html/doc/rst/prog_modification.html)
for the XN file and `APP_HW_TARGET`. If the hosted guide differs from your
release, use the corresponding `doc/rst/` sources in that checkout.

## Choose the starting application

1. Download the [USB Audio Reference Design](https://www.xmos.com/develop/usb-multichannel-audio/)
   package or clone [`sw_usb_audio` from GitHub](https://github.com/xmos/sw_usb_audio).
   Use the XTC Tools, library versions and guides that match the selected release.
2. Use `app_usb_aud_template` for a new XCORE.AI board if your selected checkout
   includes it. Otherwise, start from the closest reference application for
   your device and hardware, including for XCORE-200.
3. Keep the XN file, codec hooks and custom board code in the application.
   Use `lib_board_support` as a reference without modifying the dependency.

The [unreleased porting guide preview](https://github.com/xmos/sw_usb_audio/blob/45ac7fe9e5d6ceafb4b286421ceb22dd4cf94755/doc/rst/prog_modification.rst#L47)
covers tile and port placement, audio clocks, codec hooks, VBUS and bring-up.
Its template is absent from v9.2.0.

<!-- Maintainer follow-up: replace the preview link with the hosted porting
section once a sw_usb_audio release includes it. -->

Verify USB enumeration, then audio playback or capture, with a USB host and
the target hardware. For the build and run tools,
see [`xmos-build-system`](../xmos-build-system/SKILL.md) and
[`xmos-run-and-simulate`](../xmos-run-and-simulate/SKILL.md).
