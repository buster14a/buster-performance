# buster#6287: a bit-field's promoted value, compile time (2026-12-24)

`wf_bench --sweep`, base `a1ce77f75` against head `bd7d8a9ec` of buster14a/buster, corpora sqlite3 and shell, on the
Ryzen 7 9700X, toolchain clang 23.1.8. Both drivers are within the 1% gate.

| driver | slowest placement | table and raw samples |
| --- | --- | --- |
| `buster-wf-cc` | 1.0080 | [cc/](cc/table.md) |
| `buster-wf-opt -O2` | 1.0049 | [opt/](opt/table.md) |
