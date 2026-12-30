# ABI of packed and deeply nested structures (#6955, #6956): compile time

30 December 2026 · Ryzen 7 9700X · [PR #6993](https://github.com/buster14a/buster/pull/6993), issue #6955

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9985 | 1.0045 | 0.9990 |
| `buster-cc` | shell | 0.9979 | 1.0013 | 1.0024 |
| `buster-opt -O2` | sqlite3 | 0.9996 | 1.0047 | 0.9993 |
| `buster-opt -O2` | shell | 0.9986 | 1.0011 | 0.9990 |

Head `f6ebbba81bef8d5a48fc2f2f501f70e5e1737973`, base `a59d6f22fc495f3315880cba98f8b3e63acf254f`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=a59d6f22fc49 build/wf_bench --sweep build DIR INPUTS f6ebbba81bef
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=a59d6f22fc49 build/wf_bench --sweep build DIR INPUTS f6ebbba81bef
```

`types/` has the programs that compared the classes with clang's and gcc's, on the 4-core cloud machine:

- `g.py SEED DIR DRIVERS`: 16 functions a program with random packed, nested, atomic, union and vector types; each side of a call
  from clang, gcc, `buster-cc` and `buster-opt -O2`. Seeds 1 to 90 and 101 to 190: of 2,124 functions on which clang and gcc agree
  none is wrong; with main 35 of the first 90 programs are.
- `h.py DRIVERS`: 136 types with `_Atomic` members and repeated unions; `h2.py DRIVERS`: vectors of 32 and 64 bytes in up to 70
  structures. `wide-head.txt` and `wide-main.txt` are what `h2.py` said.
