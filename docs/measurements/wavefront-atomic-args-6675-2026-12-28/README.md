# Arguments of the atomic builtins: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6750](https://github.com/buster14a/buster/pull/6750), issue #6675

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9998 | 1.0041 | 1.0005 |
| `buster-cc` | shell | 0.9999 | 1.0025 | 1.0018 |
| `buster-opt -O2` | sqlite3 | 1.0005 | 1.0072 | 1.0010 |
| `buster-opt -O2` | shell | 1.0001 | 1.0065 | 1.0007 |

Head `c1d4521148f2b87f8ff72390d1cc59205406d913`, base `e896d92e6344624a96eea835fe9433846df343f3`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=e896d92e6344 build/wf_bench --sweep build DIR INPUTS c1d4521148f2
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=e896d92e6344 build/wf_bench --sweep build DIR INPUTS c1d4521148f2
```
