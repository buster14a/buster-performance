# The type of an expression that begins with `sizeof(type)`

buster `c41950907` over its base `62e879409`: the typer takes the operator behind `sizeof (type)` for a binary one. `buster-cc` on the 9700X,
`wf_bench --sweep` over sqlite3 and shell, eight placements, 2026-12-28.

Within the 1% gate: means of 1.0003 and 0.9997, slowest placement 1.0063. One cell read 1.0128 at first (sqlite3 at `p3696`, whose base copies
spread by up to 1.88%) and 1.0007 with twice the copies.

- `report.md`: the tables. `manifest`, `revisions`, `machine`: what was compared, and where.
- `raw.tar.xz`: every run.
