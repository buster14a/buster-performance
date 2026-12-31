Builds of everything that ships, head `c944b513e` against its base `ed2971085` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --build-times`, `014c5025e82dfba6`). Means of rounds of two builds each, with the 95% interval of head / base in brackets. A build passes if the upper end is at most +1%. A clean build's wall time may stay open, unless it's shown to be slower.

| Build | Wall time: base, s | head, s | head / base | CPU time: base, s | head, s | head / base | Rounds | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Clean, Release | 27.34 | 27.86 | +1.92% (+0.49 to +3.35) | 179.4 | 179.9 | +0.30% (-0.09 to +0.69) | 15 | passes, wall time open |
| Clean, Develop | 25.37 | 25.33 | -0.15% (-1.05 to +0.74) | 98.0 | 97.9 | -0.11% (-0.45 to +0.22) | 5 | passes |
| A declaration in the shared header | 24.38 | 24.45 | +0.30% (+0.12 to +0.47) | 62.1 | 62.2 | +0.22% (+0.09 to +0.34) | 5 | passes |
| A declaration beside the system's headers | 24.40 | 24.43 | +0.10% (-0.21 to +0.41) | 62.1 | 62.2 | +0.24% (+0.14 to +0.34) | 5 | passes |
| A declaration beside the arena's | 1.95 | 1.95 | +0.05% (-0.51 to +0.62) | 5.7 | 5.7 | +0.14% (-0.08 to +0.35) | 5 | passes |
| A function of the linker | 4.01 | 4.01 | -0.12% (-0.37 to +0.12) | 11.0 | 11.0 | -0.09% (-0.16 to -0.02) | 5 | passes |
| A function of the C compiler | 24.21 | 24.25 | +0.17% (-0.05 to +0.38) | 55.1 | 55.2 | +0.32% (+0.24 to +0.39) | 5 | passes |
evidence result times release open
evidence result times develop within
evidence result times base within
evidence result times system within
evidence result times arena within
evidence result times import within
evidence result times lower within
evidence toolchain builds-on-the-9700X f6dd5c6aa12048f6

No build is shown to be slower by more than 1%: 7 pass (1 with an open wall time), 0 undecided, 0 slower.

Compared: base `ed29710851ee2d33127c63477395af17dc99eb8c` with the tree `b3ec09dadbd6acad0be9b60431aec4851e8a56e4`, head `c944b513e8f0b8d801bfd9d68612b54b4352b175` with the tree `c2e51e0b49eb6fc55371eee9b058f917eb8a1a38`. The manifest `014c5025e82dfba6` has the hashes of what was compared.
evidence base ed29710851ee2d33127c63477395af17dc99eb8c b3ec09dadbd6acad0be9b60431aec4851e8a56e4
evidence head c944b513e8f0b8d801bfd9d68612b54b4352b175 c2e51e0b49eb6fc55371eee9b058f917eb8a1a38
evidence end
