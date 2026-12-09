xskills change log
==================

UNRELEASED
----------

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
