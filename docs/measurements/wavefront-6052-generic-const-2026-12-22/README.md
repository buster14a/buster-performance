# `_Generic` in constant expressions (buster#6052)

Base `f28430df7`, head `bb2c3b8cc`. Ryzen 7 9700X, one hold of the lock.

- `cases.txt`: 174 one-line units; `matrix.txt`: what clang, gcc, base (`-O0`, `-O2`) and head (`-O2`, `-O0`) make of each
  (`ok N` is the program's exit status; `!` marks a difference between clang and head). `matrix.sh`, `one.sh`, `pre.h` run it.
- `out/{sq,sh}PAD.txt`: `wf_bench --pair --copies 2 --reps 21` on `sqlite3.c` and `shell.c` at the eight standard pads, and
  `.raw` their samples; `out/ins.txt`: exact user instructions and branch misses. `run.sh`, `pad.sh`: how they were made.

Head's time is 0.9947 to 1.0029 of base's on `sqlite3.c` (geometric mean 0.9995) and 0.9956 to 1.0023 on `shell.c` (0.9991): no
change. Instructions: `sqlite3.c` +0.046%, `shell.c` +0.014%, `lvm.c` +0.005%, `lparser.c` +0.001%. Objects of
c-testsuite, Lua and SQLite are the same bytes.
