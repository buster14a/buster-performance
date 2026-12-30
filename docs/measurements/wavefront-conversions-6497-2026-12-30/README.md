# Conversions, indirect calls and switches: the time of buster#6712's last heads (2026-12-30)

`wf_bench --sweep` on the 9700X, five corpora, eight placements, each head over its merge base. Averages, and the slowest placement of the 40.

| head | base | driver | sqlite3 | shell | lua33 | musl1336 | ctest220 | slowest |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `55c34e4fc`, which landed | `ba2f255bd` | `buster-cc` | 1.0047 | 1.0009 | 0.9986 | 1.0018 | 1.0024 | 1.0095 |
| `55c34e4fc`, which landed | `ba2f255bd` | `buster-opt` | 1.0022 | 1.0021 | 1.0012 | 0.9998 | 1.0003 | 1.0070 |
| `da05bf64b` | `7bb719935` | `buster-cc` | 1.0012 | 0.9999 | 1.0006 | 1.0042 | 0.9983 | 1.0092 |
| `da05bf64b` | `7bb719935` | `buster-opt` | 1.0029 | 1.0026 | 1.0033 | 1.0042 | 1.0029 | **1.0154**, over the gate |

`da05bf64b` had one cell over the 1% gate, `musl1336` at p3696, twice. The two merges of `main` behind it (buster#6656, #6970, #6989) moved the code, and that cell read 1.0018.

- `sweep-cc/`, `sweep-opt/`: the head that landed. `sweep-*-da05bf64b/`: the one before. Each has the manifest, the revisions, the report, the machine, the log and the samples of each corpus.
- `lanes.py DRIVER`: 1,248 units with `__typeof__(...)*`, `_Atomic(int)*` and the like beside vector operators, against clang (accept or refuse). `main` and the head: no difference. The
  merge before its fix: 270, all of them valid units that it refused.
