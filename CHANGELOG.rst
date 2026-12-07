xskills change log
==================

UNRELEASED
----------

  * ADDED:     Testing guidance for shared ``test_support`` hardware and simulator
    runners (``Pyxrun.run()``, ``Pyxrun.Session``, ``Pyxsim.run()``, ``build()``
    and ``appargs``), discouraging custom ``xrun``/``xsim`` subprocess wrappers in
    pytest tests.
  * ADDED:     Build-system guidance to try a clean rebuild when xcc reports an
    internal error, or a symbol type mismatch at link, after a source change.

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
