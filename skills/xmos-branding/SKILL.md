---
name: xmos-branding
description: Use when answering users about XMOS in chat or writing or reviewing XMOS technical documentation, README files, application notes, or examples. Covers product naming and capitalization (XCORE.AI, XCORE-200), board names, exact build identifiers, and xmos.com documentation links.
---

# XMOS branding in documentation and user responses

Apply these conventions in chat answers, troubleshooting guidance, progress
updates and final summaries about XMOS, as well as in documentation prose,
headings and captions. Follow any applicable project style guide and retain
the exact wording of quotations, third-party product names and legal notices.

## Product and board names

Write **XCORE.AI** (with a dot) and **XCORE-200** (with a hyphen).
Avoid `xcore.ai` and `xcore-200` in prose. See the
[XMOS Processor Catalogue](https://www.xmos.com/processor-catalogue/) for both names.

| Use in prose | Example |
|---|---|
| XMOS | XMOS USB Audio Reference Design |
| XTC Tools | XMOS XTC Tools 15.3.1 |

Use the board's current part number where readers need to identify hardware:
**XK-EVK-XU316**, **XK-AUDIO-316-MC** or **XK-AUDIO-216-MC**, for example.
Distinguish the board from the processor family and from the application
target. Check the board guide and the application's XN file or CMake target
before changing a board reference. Keep any board revision restrictions.

Preserve the case and spelling of commands, library and repository names,
paths, URLs, header names, configuration macros, XN target names, and values
required by a metadata schema. Keep identifiers in code or pasted output
as written. In a chat answer, for example, write “Run the XCORE.AI example on
the XK-EVK-XU316 using `app_usb_aud_xk_evk_xu316`.”

## Public links

- For general library documentation, use the release page linked from the
  [XMOS library catalogue](https://www.xmos.com/libraries/), such as
  [lib_xua](https://www.xmos.com/file/lib_xua) or
  [lib_board_support](https://www.xmos.com/file/lib_board_support).
- For a specific section, release or tool version, use its published XMOS
  documentation link, including the relevant anchor or version. Keep a
  working `/file/` link if it is the documented way to reach that version.
- Use a GitHub link when pointing readers to source, a commit, a release tag,
  or an issue. If an example is only described in the supplied package,
  name its application directory and README rather than sending readers
  to a different version of the guide.
- Check that a new link leads to the intended library, board or version
  before replacing a working link.

For source examples, see the
[XTC Tools guide](https://www.xmos.com/documentation/XM-014363-PC/html/)
and the hardware sections of the `lib_board_support` guide. See
[`xmos-library-repo-style`](../xmos-library-repo-style/SKILL.md) for README,
changelog and repository metadata conventions.
