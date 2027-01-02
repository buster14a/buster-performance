Builds of everything that ships, head `6104557cc` against its base `dd00620d5` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --build-times`, `5a0e1cd2409fe21f`). Means of rounds of two builds each, with the 95% interval of head / base in brackets. A build passes if the upper end is at most +1%. A clean build's wall time may stay open, unless it's shown to be slower.

| Build | Wall time: base, s | head, s | head / base | CPU time: base, s | head, s | head / base | Rounds | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Clean, Release | 29.33 | 28.62 | -2.41% (-3.86 to -0.95) | 141.3 | 141.6 | +0.19% (-0.19 to +0.56) | 10 | passes |
| Clean, Develop | 27.13 | 27.19 | +0.23% (-0.35 to +0.81) | 83.8 | 83.8 | -0.01% (-0.11 to +0.09) | 10 | passes |
| A declaration in the shared header | 26.73 | 26.76 | +0.13% (-0.27 to +0.53) | 64.9 | 64.9 | -0.02% (-0.10 to +0.07) | 10 | passes |
| A declaration beside the system's headers | 0.76 | 0.76 | +0.08% (-0.42 to +0.58) | 4.7 | 4.7 | +0.18% (+0.02 to +0.35) | 5 | passes |
| A declaration beside the arena's | 0.57 | 0.57 | -0.30% (-1.26 to +0.66) | 4.1 | 4.1 | -0.21% (-1.08 to +0.67) | 5 | passes |
| A function of the linker | 0.86 | 0.86 | -0.00% (-0.30 to +0.30) | 0.9 | 0.9 | -0.01% (-0.36 to +0.34) | 5 | passes |
| A function of the C compiler | 26.59 | 26.58 | -0.04% (-0.58 to +0.50) | 58.7 | 58.8 | +0.05% (-0.10 to +0.20) | 5 | passes |
evidence result times release within
evidence result times develop within
evidence result times base within
evidence result times system within
evidence result times arena within
evidence result times import within
evidence result times lower within
evidence toolchain builds-on-the-9700X f6dd5c6aa12048f6

No build is slower by more than 1%: 7 pass (0 with an open wall time), 0 undecided, 0 slower.

Compared: base `dd00620d580967f34ced5bf5c3ddeaaf40872208` with the tree `341629891bfd5f5ba3e208e7232367e39cbc1aa0`, head `6104557cce80fc6e99d8946db728f07ad552cf2f` with the tree `24a6f8b2f0c78160d5a23706d2824e78ed16a039`. The manifest `5a0e1cd2409fe21f` has the hashes of what was compared.
evidence base dd00620d580967f34ced5bf5c3ddeaaf40872208 341629891bfd5f5ba3e208e7232367e39cbc1aa0
evidence head 6104557cce80fc6e99d8946db728f07ad552cf2f 24a6f8b2f0c78160d5a23706d2824e78ed16a039
evidence end
