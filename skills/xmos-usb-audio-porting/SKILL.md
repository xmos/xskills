---
name: xmos-usb-audio-porting
description: Use when porting XMOS USB Audio (sw_usb_audio or lib_xua) to a custom board, selecting a USB Audio reference application or template, or bringing up USB enumeration and audio on new hardware. Covers XN target and port mapping, USB and audio tile placement, codec I²C and audio hardware callbacks, MCLK and I²S/TDM, VBUS and USB IDs, and hardware validation.
---

# Porting XMOS USB Audio

Follow [Porting to custom hardware](https://www.xmos.com/documentation/XM-008854-UG/html/doc/rst/prog_modification.html#usb-audio-porting)
in the USB Audio User Guide. It covers the application XN file, tile and port
placement, audio clocks, codec hooks, VBUS and hardware bring-up.

## Choose the starting application

1. Download the [USB Audio Reference Design](https://www.xmos.com/develop/usb-multichannel-audio/)
   package or clone [`sw_usb_audio` from GitHub](https://github.com/xmos/sw_usb_audio).
   Use the XTC Tools, library versions and guides that match the selected release.
2. Start with `app_usb_aud_template` for a new XCORE.AI board. Use a matching
   reference application when adapting similar hardware or targeting XCORE-200.
3. Keep the XN file, codec hooks and custom board code in the application.
   Use `lib_board_support` as a reference without modifying the dependency.

Use the guide's **Bring up the board** steps with a USB host and the target
hardware. If the hosted guide differs from the release you are porting, check
`doc/rst/prog_modification.rst` in that checkout. For the build and run tools,
see [`xmos-build-system`](../xmos-build-system/SKILL.md) and
[`xmos-run-and-simulate`](../xmos-run-and-simulate/SKILL.md).
