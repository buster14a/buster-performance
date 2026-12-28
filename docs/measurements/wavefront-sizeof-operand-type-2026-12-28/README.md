# The type of an expression that begins with `sizeof(type)`

buster `c41950907` (buster#6683) over its base `62e879409`: the typer takes the operator behind `sizeof (type)` for a binary one. Both drivers on
the 9700X, `wf_bench --sweep` over sqlite3 and shell, eight placements, 2026-12-28. Both are within the 1% gate.

| driver | sqlite3, mean | shell, mean | slowest placement |
| --- | ---: | ---: | ---: |
| `buster-cc` | 1.0003 | 0.9997 | 1.0063 |
| `buster-opt -O2` | 1.0011 | 0.9999 | 1.0035 |

One cell of `buster-cc` read 1.0128 at first (sqlite3 at `p3696`, whose base copies spread by up to 1.88%) and 1.0007 with twice the copies.

`cc/` and `opt/` have for each driver:

- `report.md`: the tables. `manifest`, `revisions`, `machine`: what was compared, and where.
- `raw.tar.xz`: every run.
