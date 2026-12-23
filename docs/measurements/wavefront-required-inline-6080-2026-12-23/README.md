# buster-wf-opt expands the calls that nothing else defines: what it costs to compile (buster#6080)

2026-12-23, Ryzen 7 9700X. Base is buster `9dd989d2e` (`main`), head is `31e579b71`, its only commit.

**No measurable cost.** The four programs below call no function that the change is for, their objects are the same bytes, and the
instruction counts differ by less than 0.02%.

| `buster-wf-opt -O2` | Instructions, base | Instructions, head | Time, head to base: mean of 8 placements | Lowest and highest |
| --- | ---: | ---: | ---: | --- |
| `sqlite3.c` | 454,469,851 | 454,470,602 | 1.003 | 0.998 to 1.008 |
| Lua, 33 files | 222,176,682 | 222,189,092 | 1.001 | 0.997 to 1.005 |
| `radbin_main.c` | 371,436,846 | 371,429,267 | 1.001 | 0.996 to 1.004 |
| `raddbg_main.c` | 1,538,473,270 | 1,538,287,543 | 1.003 | 0.999 to 1.009 |

- **`sqlite3.c`'s 0.3% is code placement.** Head runs 751 more instructions of 454 million. The sign changes with the placement
  (0.998 at two of them), and `main` itself spans 0.7% over the placements (45.65 to 45.99 ms). Eleven functions changed, none of
  them hot in this program, and what lies behind them in the file moved by 1,296 bytes.
- **`buster-wf-cc`** isn't in the table: `wf_cc.o` is byte-identical.

## How it was run

- `build.sh` builds the drivers for the Zen 5 host target in a cloud container (clang 23.1.4), at the guide's eight placements:
  `BUSTER_WF_HOT_PAD_BYTES` and `wf_pad.c` at the same 0, 528, 1056, 1584, 2112, 2640, 3168 and 3696 bytes.
  `wf_bench --check-placements` found no two alike, and head's hot symbols at base's offsets.
- `queue-s1.sh` and `queue-s1d.sh` run `run2.sh` under the host's lock, four holds of under two minutes: `wf_bench --pair`, base and
  head interleaved, 10 to 15 rounds. `sqlite3.c` was run a second time with four fresh copies of each file. That run is the one in the
  table above; the first, with one copy, read 1.005 on average (`table.tsv`).
- Counts are `perf stat -r 5` at the first placement.
- `same.sh` compared the objects in the container: `sqlite3.c`, `shell.c`, Lua, c-testsuite and three RAD programs at `-O1`, `-O2` and
  `-O3`, 777 pairs. One of `lnk.c` differed by its `__TIME__` and was the same in five repeats.

`table.sh raw` makes `table.tsv` from `raw/`. `raw/*/host.txt` has the SHA-256 of each executable, and `raw/samples.tar.xz` every sample.
