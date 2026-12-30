# Wavefront signaling NaN builtins __builtin_nansf/nans/nansl (#6783)

9700X post-review qualification sweeps for [buster#7169](https://github.com/buster14a/buster/pull/7169)
(head `209b7e99a56928c37c5bad96c700fcbf192b533a` vs base `5314f69e880d337dabe4587f6babb21209ba233b`):

- `sweep-cc/`: `buster-cc` on `sqlite3,shell` — PASS (`sqlite3` mean 0.9991, slowest 1.0039; `shell` mean 0.9988, slowest 1.0061).
- `sweep-opt/`: `buster-opt -O2` on `sqlite3,shell` — PASS (`sqlite3` mean 1.0006, slowest 1.0067; `shell` mean 1.0003, slowest 1.0073).
- `sweep-cxx/`: `buster-cxx` on `headers` — PASS (mean 0.9994, slowest 1.0020).
- `runtime/same-objects.txt`: `samerun.sh` comparing `buster-opt` (`-O2` and `-O2 --wf-opt`) on `speedtest1`, `sqlite3`, all 34 Lua units, and `radbin` — **74 same, 0 different**.
