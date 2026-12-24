# buster#6240: zeros behind a directive's copied text, compile time (2026-12-24)

`wf_bench --sweep`, base `c43eb09ba` against head `ecf0a1e11` of buster14a/buster (pull request buster14a/buster#6313),
on the Ryzen 7 9700X. All three sweeps are within the 1% gate.

| driver | corpora | sweep | slowest placement | table and raw samples |
| --- | --- | --- | --- | --- |
| `buster-wf-cc` | sqlite3, shell | `8e2351951c04b3f0` | 1.0040 | [cc/](cc/table.md) |
| `buster-wf-cc` | lua33, musl1336, ctest220 | `14490cb18c99d2b2` | 1.0071 | [cc-small/](cc-small/table.md) |
| `buster-wf-opt -O2` | all five | `81cd778eb2d10c9f` | 1.0034 | [opt/](opt/table.md) |
