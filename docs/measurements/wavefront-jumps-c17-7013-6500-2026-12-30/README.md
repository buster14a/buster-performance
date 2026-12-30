# Wavefront jumps past VM declarations and C17 diagnostics (#7013, #6500)

9700X post-review qualification sweeps for [buster#7154](https://github.com/buster14a/buster/pull/7154)
(head `a9f0d58fe9e30815d5593ea76d4bba02b17a20d8` vs base `5314f69e880d337dabe4587f6babb21209ba233b`):

- `sweep-cc/`: `buster-cc` on `sqlite3,shell` — PASS (`sqlite3` mean 1.0009, slowest 1.0047; `shell` mean 0.9998, slowest 1.0048).
- `sweep-opt/`: `buster-opt -O2` on `sqlite3,shell` — PASS (`sqlite3` mean 1.0012, slowest 1.0052; `shell` mean 1.0006, slowest 1.0023).
- `sweep-cxx/`: `buster-cxx` on `headers` — PASS (mean 0.9999, slowest 1.0015).
- `runtime/same-objects.txt`: `samerun.sh` comparing `buster-opt` (`-O2` and `-O2 --wf-opt`) on `speedtest1`, `sqlite3`, all 34 Lua units, and `radbin` — **74 same, 0 different**.
