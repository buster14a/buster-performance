# Objects declared with `alias` (buster#5855, buster#5887): compile time, 2026-12-22

The change adds a branch where an expression names an object whose symbol does not exist yet. This checks the 1% gate.

- **Arms:** `base` is buster `ebea2cb`, `head` is `b313288` (the PR's commit before it merged main). `buster-wf-cc`,
  built with the guide's flags for `-march=znver5` plus `-fno-stack-protector` by Ubuntu clang 23.1.8 in a cloud
  container; SHA-256 in `sums`.
- **Run:** Ryzen 7 9700X, CPU 2, one `exclusive.sh` hold a corpus (`run.sh`, `all.sh`): `wf_bench --pair --copies 4`,
  fresh processes, arms interleaved. Default code placement only, no placement sweep.

| Corpus | Base (ms) | Head (ms) | Head / base, after itself | Base's copies' spread |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 8.882 | 8.853 | 0.9968 | 0.17% |
| Lua, 33 units, one batch | 7.726 | 7.715 | 0.9986 | 1.31% |
| musl, 1,336 units, one batch | 25.744 | 25.770 | 1.0010 | 0.57% |

No corpus is more than 0.1% slower. Lua's and musl's differences are inside the base's own spread. SQLite's 0.3% gain is
outside it, but at one placement it is not shown to be the code's.

`*.txt` are the summaries, `*.raw` every sample, `musl.list` musl's units.
