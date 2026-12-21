# buster#5570: atomic floating-point RMW and seq_cst stores, 9700X paired 1% gate

PR: https://github.com/buster14a/buster/pull/5757. Base `e5323c4bbd6ec59f2962a53df7563e0db8234e18` (main);
head `59b384d0ffe6539212dc927705db1ed87f807cf6`. Ryzen 7 9700X (`benchpress`); every run held
`exclusive.sh` on its own. Clang 23.1.4 (`toolchain.txt`), `wf_cc.c` built `-O3 -march=znver5`. Linked after
`wf_pad.c` at placements 0, 512 and 1024 bytes. `wf_bench --cpu 2 --reps 49 --repeat 2 --pair` in orders aa (A/A),
ab and ba, on SQLite's `sqlite3.c` (9,507,037 B) and `shell.c` (1,182,638 B). `measure.sh` is adapted from the
#5734 gate's; `gate_check.py` is that gate's, unchanged.

All 18 runs returned 0 (`outcomes.tsv`). The objects are byte-identical between base and head (`identity.txt`):
neither input uses `_Atomic`, so the change emits nothing new for them.

| corpus | A/A 95% interval, all placements | A/B & B/A 95% interval, all placements |
| --- | --- | --- |
| sqlite3 | -0.248% to +0.198% | -1.516% to +0.458% |
| shell | -0.186% to +0.176% | -1.211% to +0.072% |

Both clear the 1% gate (upper bound < +1%). The low end comes from placement 0 alone: head reads 1.2–1.3% faster
there on sqlite3 and 0.7–0.9% on shell, while 512 and 1024 read -0.2% to +0.2%. With identical objects, that is the
layout of the compiler's own code moving (the change adds cold atomic emitters), not a speedup. Per-row medians are
in `gate-summary.tsv`. Each `*.log` has `ps` and `/proc/loadavg` from before and after its run, inside the hold.
