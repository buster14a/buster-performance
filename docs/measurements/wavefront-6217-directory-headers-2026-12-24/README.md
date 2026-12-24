# buster#6217: a directory is no header, compile time (2026-12-24)

`wf_bench --sweep`, base `c43eb09ba` against head `79e235031` of buster14a/buster, on the Ryzen 7 9700X. Both drivers are
within the 1% gate.

| driver | corpora | slowest placement | table and raw samples |
| --- | --- | --- | --- |
| `buster-wf-cc` | sqlite3, shell, lua33, musl1336, ctest220 | 1.0099 | [cc/](cc/table.md) |
| `buster-wf-opt -O2` | sqlite3, shell | 1.0032 | [opt/](opt/table.md) |
