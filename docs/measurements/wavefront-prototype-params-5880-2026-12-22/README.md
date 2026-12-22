# Wavefront: prototype parameters read with the full declarator reader (buster #5880, #5881)

[buster14a/buster#5924](https://github.com/buster14a/buster/pull/5924), Ryzen 7 9700X, 2026-12-22, under the host lock.
Gate: head at most 1% slower than main.

- **Arms:** main `229bb52` (`base-cc`, SHA-256 `6ffdc49986300243bbe20ace741f78ba8ec456f12edafa2c6a89d6cc2474a368`) and
  head `df41c80` (`head-cc`, `55baf91780800bd18d5b35c8ae20dd810fea28a0a203505f9b6b450255d0d96e`). The PR's `1a0a76f` adds
  only census lists, so its driver is the same. Both were built in a cloud container by Ubuntu clang 23.1.8 with
  `docs/commands/wavefront.md`'s `buster-wf-cc` command for `znver5`.
- **Method:** `wf_bench --pair --copies 4 --repeat 2 --cpu 2`, in three holds (`go2.sh`, `ab.sh`). The ratio is head's mean
  of its copies' after-itself medians over main's. `ab.sh`'s filter dropped `wf_bench`'s ratio lines, so `ratios.py`
  computes them from `raw/` (`ratios.txt`).

| Corpus | main, ms | head / main | main's copies' spread |
| --- | ---: | ---: | ---: |
| hello | 0.287 | 1.0029 | 1.24% |
| sqlite3.c | 8.662 | 0.9984 | 0.22% |
| shell.c | 3.264 | 0.9996 | 0.25% |
| Lua, 33 units | 7.655 | 0.9991 | 0.14% |
| musl, 1,336 units | 25.497 | 1.0031 | 0.54% |
| c-testsuite, 220 units | 2.344 | 0.9973 | 0.34% |
| raddbg | 33.033 | 0.9985 | 0.37% |
| radbin | 9.320 | 0.9991 | 0.11% |
| lnk | 11.975 | 0.9909 | 3.14% |

Within the gate on all nine. The two ratios above 1 are inside main's own spread, and so is lnk's: none of the three shows a
change. One code placement was timed, and no counters were read.
