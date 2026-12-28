# Register variables in Wavefront: compile time

[PR #6642](https://github.com/buster14a/buster/pull/6642) refuses register variables at file scope ([#5901](https://github.com/buster14a/buster/issues/5901)) and ends a local's assembler name with its scope ([#5903](https://github.com/buster14a/buster/issues/5903)). `wf_bench --sweep` timed `6b1578eee` against its merge base `9229b27d8` on the Ryzen 7 9700X. The PR's next commit, `1b559ae83`, changes tests only.

Ratios are head's time divided by the base's over eight placements. Both drivers are within the 1% gate.

| Driver | Corpus | Mean | Slowest |
| --- | --- | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0002 | 1.0030 |
| `buster-cc` | shell | 1.0012 | 1.0038 |
| `buster-opt -O2` | sqlite3 | 0.9985 | 1.0036 |
| `buster-opt -O2` | shell | 0.9994 | 1.0038 |

[`cc`](cc/report.md) and [`opt`](opt/report.md) have the full tables, the raw samples, the manifests with the inputs' and drivers' hashes, and the machine's state.
