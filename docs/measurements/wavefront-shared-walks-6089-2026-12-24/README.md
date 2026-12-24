# One text for both walks: compile time

[buster#6089](https://github.com/buster14a/buster/issues/6089), pull request A of three. The walks over expressions and over
function bodies are one text, compiled once for `-O0`'s emitter and once for the optimizer's front end. This is what that
costs `buster-wf-opt -O2`: nothing. Head `03fb700ab` over its base `91f4af9aa`, one `wf_bench --sweep` on the Ryzen 7 9700X
(`table.md`, `manifest`, `run.log`; the samples were `raw.tar.xz`, see `ARCHIVED.tsv`).

| | |
| --- | --- |
| `buster-wf-cc` | the same object file (`wf_cc.o`), so it isn't timed |
| Means over eight placements | 1.0001 `sqlite3.c`, 1.0005 Lua, 1.0002 `radbin_main.c`, 1.0001 `lnk.c` |
| Slowest placement | 1.0035 |
| `.text.wf_opt_b1` | 22,553 bytes, 22,404 before |
