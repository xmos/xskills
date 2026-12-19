xskills change log
==================

UNRELEASED
----------

  * ADDED:     A timing analysis skill for the XMOS Timing Analyser (XTA):
    checking whether the toolchain includes it, annotating C and XC code,
    checking timing at link time and reading the results.
  * ADDED:     An XMOS diagram skill covering task and tile shapes, colour,
    and editable SVG figures.
  * CHANGED:   Capability discovery applies to the building blocks of new
    code, including libraries: reuse suitable XMOS libraries for standard
    peripherals and protocols.
  * ADDED:     Task-based skill routing, XC integration guidance, and a skill
    for porting third-party C.
  * ADDED:     Guidance on verifying dependency checkout provenance, budgeting
    memory per tile, capturing target data, bounding diagnostic strings, and
    separating host tests from board-dependent checks.
  * FIXED:     Stack-sizing guidance explains where to put ``fptrgroup``
    annotations and how to check callback membership.

1.0.4
-----

  * ADDED:     Numeric guidance on choosing bit-exact or tolerance-based DSP
    checks and validating recursive filters.
  * ADDED:     Branding guidance for product and board names, case-sensitive
    identifiers, and public documentation links.
  * ADDED:     A USB Audio porting skill for choosing a starting application
    and bringing up custom hardware (#2).
  * ADDED:     A performance optimisation skill for finding bottlenecks and
    measuring improvements on XCORE.AI.
  * ADDED:     Guidance on assertions, runtime validation and release
    configuration in embedded C (#34).
  * CHANGED:   Guide new Python tests and scripts to the shared runners in
    ``test_support`` and preserve existing dependency pins. Add Pyxsim
    troubleshooting for tool activation, XSI loading and simulator timeouts.
  * CHANGED:   Printing guidance covers the ``logging_conf.h`` configuration
    header and links to the published ``lib_logging`` guide.

1.0.3
-----

  * ADDED:     Guidance on stale buffered output timestamps and scheduling
    the next port transfer.
  * ADDED:     Testing guidance for shared ``test_support`` hardware and simulator
    runners (``Pyxrun.run()``, ``Pyxrun.Session``, ``Pyxsim.run()``, ``build()``
    and ``appargs``), discouraging custom ``xrun``/``xsim`` subprocess wrappers in
    pytest tests.
  * ADDED:     Build-system guidance to try a clean rebuild when xcc reports an
    internal error, or a symbol type mismatch at link, after a source change.
  * FIXED:     Build-system example now pins dependency releases that support
    XCommon CMake (lib_i2c 6.4.1, lib_i2s 6.0.1).
  * FIXED:     xSCOPE probe example uses the generated upper-case probe
    identifier.
  * FIXED:     Corrected guidance for hardware timer triggers, PAR_JOBS thread
    budgeting and lock hand-over.
  * FIXED:     Corrected build and flashing guidance for XN inputs and
    upgrade-only images, with links to the tools manuals.
  * FIXED:     Clarified xSCOPE text output in xsim, simulator Loopback plugin
    filenames and early stops in scripted XGDB sessions.
  * FIXED:     Clarified lib_xcore guidance for matching channel transfers,
    port input waits, timer cases in select and XTC 15.3.1 clock header order.
  * FIXED:     Clarified that a buffered timed input targets the timestamp of
    the last sample in the returned word.
  * FIXED:     Documented 16-bit buffered transfers on native 16-bit XS3 ports.
  * ADDED:     Guidance to reuse the existing build directory for iterative
    builds (#29).
  * ADDED:     Guidance to keep application changes out of dependency sources
    unless a dependency change is part of the task (#30).
  * ADDED:     Guidance on XSIM clock, peripheral register and link timing
    limitations on XU316.

1.0.2
-----

  * ADDED:     Step-by-step process for designing a port-map in the
    pin-mapping guidance.
  * CHANGED:   Language guidance made neutral between C and XC.
  * CHANGED:   Application-note READMEs now keep the Development repo and
    Support sections.
  * FIXED:     Clarified fixed USB/MIPI port mappings, port precedence, xSCOPE
    connectivity and unused-pin reporting in the pin-mapping guidance.

1.0.1
-----

  * FIXED:     Removed automatic ownership, licence and vendor assumptions. Agents preserve
    existing notices and use only project-supplied instructions for legal-metadata edits;
    otherwise they add no attribution and continue coding without ownership questions.

1.0.0
-----

  * Initial release
