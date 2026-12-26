# Composite types of variable arrays: both drivers on the 9700X

December 26, 2026, for [buster#6459](https://github.com/buster14a/buster/pull/6459). It fixes two silent bugs in the composite type of two
arrays, and gives some functions their place in the table of modules.

`wf_bench --sweep` compares `ebf1ef4ce` with its merge base `7ae4aa971`, with all eight corpora at eight placements.

| Driver | Slowest placement | Means of the eight corpora | Gate of 1% |
| --- | ---: | --- | --- |
| `buster-wf-cc` | 1.0088 (`ctest220`) | 0.9981 to 1.0020 | within |
| `buster-wf-opt -O2` | 1.0066 (`ctest220`) | 0.9987 to 1.0021 | within |

**The pull request's head is `29304f77d`.** It has `main` up to `4d91690cb` merged in, and lines in `tools/ci/modules.txt`. `main` changed none of the functions that this change touches, and the lines
are read by no compiler, so the sweeps hold for it.

`raw/` has both reports, the manifests with the hashes of what was compared, and the samples.
