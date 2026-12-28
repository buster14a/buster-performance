# Any number of lines and `used` functions, and no gaps in .bss (#6105, #6580, #6587)

[buster#6644](https://github.com/buster14a/buster/pull/6644), head `53f57875b` over its merge base `bf6e5c289`, on the
Ryzen 7 9700X with `wf_bench --sweep`: eight placements, five corpora.

| driver | means | slowest placement |
| --- | --- | --- |
| `buster-cc` | 0.9979 to 1.0007 | 1.0098 (ctest220, where `main` again reads 1.0090) |
| `buster-opt -O2` | 0.9969 to 1.0000 | 1.0061 (shell) |

Both are within the 1% gate. `cc/` and `opt/` have each sweep's `report.md`, `manifest`, `run.log` and raw samples.

`merged/` has the same for the head that was queued, `f2ad19dd8`, over `main` at `1c4e6c05d`, which has #6583's memory front:

| driver | means | slowest placement |
| --- | --- | --- |
| `buster-cc` | 0.9998 to 1.0023 | 1.0078 (sqlite3) |
| `buster-opt -O2` | 0.9982 to 1.0003 | 1.0084 (musl1336) |
