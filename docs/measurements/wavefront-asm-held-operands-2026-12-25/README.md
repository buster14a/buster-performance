# Inline assembly's memory operand in a register (buster#6426)

2026-12-25, Ryzen 7 9700X, under its lock. **The fix costs no measurable compile time: within the 1% gate for both drivers.** `wf_bench --sweep`, base `e91559581`.

| corpus | `buster-wf-cc` mean | slowest | `buster-wf-opt -O2` mean | slowest |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | 0.9985 | 1.0025 | 1.0007 | 1.0039 |
| shell | 0.9986 | 1.0024 | 0.9995 | 1.0026 |
| musl1336 | 0.9993 | 1.0038 | 1.0039 | 1.0079 |

The tables with all eight placements are in [sweep-cc/report.md](sweep-cc/report.md) (head `d8bdb15f1`) and [sweep-opt/report.md](sweep-opt/report.md) (head `f271cb035`). The heads differ in the test fixture only.
