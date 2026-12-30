Builds of everything that ships, head `fde5f7b19` against its base `ef7f31cd4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --build-times`, `e5569300baaec1a8`). Means of rounds of two builds each, with the 95% interval of head / base in brackets. A build passes if the upper end is at most +1%. A clean build's wall time may stay open, unless it's shown to be slower.

| Build | Wall time: base, s | head, s | head / base | CPU time: base, s | head, s | head / base | Rounds | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Clean, Release | 27.70 | 28.92 | +4.45% (+1.77 to +7.12) | 174.2 | 178.5 | +2.48% (+1.96 to +3.00) | 5 | **slower** |
| Clean, Develop | 25.61 | 26.61 | +3.89% (+2.28 to +5.51) | 94.5 | 97.9 | +3.60% (+3.12 to +4.07) | 5 | **slower** |
| A declaration in the shared header | 24.74 | 25.61 | +3.50% (+2.93 to +4.07) | 59.3 | 62.8 | +5.85% (+5.64 to +6.06) | 5 | **slower** |
| A declaration beside the arena's | 1.92 | 1.93 | +0.22% (-0.54 to +0.99) | 5.7 | 5.7 | -0.10% (-0.31 to +0.10) | 5 | passes |
| A function of the linker | 3.99 | 3.98 | -0.15% (-0.67 to +0.38) | 11.0 | 11.0 | -0.11% (-0.38 to +0.15) | 5 | passes |
| A function of the C compiler | 24.52 | 25.41 | +3.64% (+3.00 to +4.28) | 52.4 | 55.9 | +6.67% (+6.53 to +6.81) | 5 | **slower** |
evidence result times release slower
evidence result times develop slower
evidence result times base slower
evidence result times arena within
evidence result times import within
evidence result times lower slower
evidence toolchain builds-on-the-9700X f6dd5c6aa12048f6

**Not every build passes**: 2 pass (0 with an open wall time), 0 undecided, 4 slower.

Compared: base `ef7f31cd4abc5ad3e8ae19958656be59cc1cea79` with the tree `937d3ee0c56e1b19f3991d6299384ed618b77fa5`, head `fde5f7b195629ce271c37b1840c7ed0aa09700be` with the tree `5657c4b6fa5cb2f9f1a95303caef7250f1de59de`. The manifest `e5569300baaec1a8` has the hashes of what was compared.
evidence base ef7f31cd4abc5ad3e8ae19958656be59cc1cea79 937d3ee0c56e1b19f3991d6299384ed618b77fa5
evidence head fde5f7b195629ce271c37b1840c7ed0aa09700be 5657c4b6fa5cb2f9f1a95303caef7250f1de59de
evidence end
