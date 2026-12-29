# Line numbers in calls over several lines (#6237): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6943](https://github.com/buster14a/buster/pull/6943), issue #6237

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0017 | 1.0051 | 1.0000 |
| `buster-cc` | shell | 0.9993 | 1.0023 | 0.9982 |
| `buster-opt -O2` | sqlite3 | 0.9986 | 1.0055 | 1.0004 |
| `buster-opt -O2` | shell | 1.0005 | 1.0073 | 0.9996 |

Head `6bd2782a8d78d1b4736bc68e2cdf1a22c3e7803d`, base `0ec2b18bcaa410b8c9efdd2763db800f3d24143b`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=0ec2b18bcaa4 build/wf_bench --sweep build DIR INPUTS 6bd2782a8d78
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=0ec2b18bcaa4 build/wf_bench --sweep build DIR INPUTS 6bd2782a8d78
```
