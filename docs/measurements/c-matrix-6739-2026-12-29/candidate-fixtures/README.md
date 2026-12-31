# Additional C fixtures for the next maintainer

The files below are ordinary one-translation-unit candidates from the
listed DeepSeek Flash jobs. Each uses BUSTER_CASE values 1 through 16.
They are outside the required suite. Check the source assumptions and
the reference results before adopting any case as an expectation.

| Source | Related issue | Proposed modes | Job | Historical rows |
| --- | --- | --- | --- | ---: |
| [cpowiform17](cpowiform17.c) | [#6897](https://github.com/buster14a/buster/issues/6897) | c17 gnu17 | 261229-103046-5909 | — |
| [cconstexpr23](cconstexpr23.c) | [#6771](https://github.com/buster14a/buster/issues/6771) | c23 gnu23 | 261229-111207-50b1 | — |
| [cvararg23](cvararg23.c) | [#6768](https://github.com/buster14a/buster/issues/6768) | c23 gnu23 | 261229-111218-15e2 | — |
| [cuchar23](cuchar23.c) | [#6769](https://github.com/buster14a/buster/issues/6769) | c23 gnu23 | 261229-111213-28b6 | — |
| [ccharsets99](ccharsets99.c) | [#5915](https://github.com/buster14a/buster/issues/5915) | c99 gnu99 | 261229-110031-dd7d | — |
| [cgenrotate17](cgenrotate17.c) | [#6901](https://github.com/buster14a/buster/issues/6901) | c17 gnu17 | 261229-110026-0bc5 | — |
| [cvaabi17](cvaabi17.c) | [#6739](https://github.com/buster14a/buster/issues/6739) | c17 gnu17 | 261229-104321-7e6f | — |
| [cfltround11](cfltround11.c) | [#6882](https://github.com/buster14a/buster/issues/6882) | c11 gnu11 | 261229-104315-f06b | — |
| [cbitprec23](cbitprec23.c) | [#6767](https://github.com/buster14a/buster/issues/6767) | c23 gnu23 | 261229-104325-05bd | [160](cbitprec23-b42b.tsv) |
| [cgencount17](cgencount17.c) | [#6900](https://github.com/buster14a/buster/issues/6900) | c17 gnu17 | 261229-110037-203c | — |
| [cnull23](cnull23.c) | [#6772](https://github.com/buster14a/buster/issues/6772) | c23 gnu23 | 261229-111202-53c8 | — |
| [cfastmath17](cfastmath17.c) | [#5565](https://github.com/buster14a/buster/issues/5565) | c17 gnu17 | 261229-110020-c363 | — |
| [ctypedov17](ctypedov17.c) | [#6898](https://github.com/buster14a/buster/issues/6898) | c17 gnu17 | 261229-104330-68a2 | — |
| [cfixed23](cfixed23.c) | [#6770](https://github.com/buster14a/buster/issues/6770) | c23 gnu23 | 261229-103041-6589 | [160](cfixed23-b42b.tsv) |
| [cdesign23](cdesign23.c) | [#6739](https://github.com/buster14a/buster/issues/6739) | c23 gnu23 | 261229-102247-eaa1 | [160](cdesign23-b42b.tsv) |

The three earlier result tables were run on [b42ba9848](https://github.com/buster14a/buster/commit/b42ba9848ec26a7eb366af3eaec2702ee474122c).
The corresponding inputs match these files byte for byte. Use the
[separate compiler configurations](../recheck-121f20e2c/README.md)
and link with libm where required. No current result or coverage credit
is assigned to these files. In particular check signed out-of-range
conversions in the bit-precise cases against the target implementation.
Keep the prefixed extension calls separate from claims about ISO C.
