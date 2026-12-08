# The driver gate's options to the tape path: G1 and G2 (buster#4251), 2026-12-08

buster#4251 (buster#4243's list 3) takes the driver gate's option terms out a row group at a time, so that a `-c`
with one of those options goes to the tape path first. The issue's gate for each is **G1** with that option (the tape
path faster than the full pipeline it leaves on `sqlite3.c`, Lua 5.4.8's 33 units, musl's 1,355 and an empty unit, and
its code not slower) and **G2** (the plain `-c sqlite3.c` count doesn't move). An option that only changes how the path
reads or writes (standard input, `-o -`) needs the compile half.

Each slice is a directory here, its own run of the same scripts (`scripts/`), adapted from
`tape-no-builtin-4251-2026-12-08` (buster#4499) and parameterized:

- `SLICE`: the slice's directory; `OPTION`: the option on both sides; `HEAD_COMMIT`: the pull request's head;
  `BASE_COMMIT`: main `24439e29`, where the gate sends the command to the full pipeline (Tier 0).
- `MODE` (`setup.sh`'s `mode_line`): `stdout` writes each object to `-o -` (`runlist -q` discards it), `stdin` reads
  each source from standard input (`-x c -c - < file`, with `-iquote` of the source's directory for its quoted
  includes). The `sqliteplain` lists (G2) are always the plain command.
- `run.sh` is the full series (census, compiles, links, programs); `run-compile.sh` the compile half alone.
- `TS` (`common.sh`): each slice's objects and programs in a directory of its own, as series overlapped between their
  lock holds. The first slice (`refused`) and the two io runs began before it was added and used `T` itself.

On benchpress (Ryzen 7 9700X), each step under the 9700X lock on its own, every timed run on CPU 2 with `perf stat`;
each side a Release build of its own tree (`BUSTER_DEBUG_INFO=0`); compiles 11 rounds after a warm-up (musl's 5), the
sides alternating first; programs 11 rounds after a warm-up. Every figure is the median. The inputs are checked by
hash (`*/results/inputs.sha256`). The compiles' standard error is recorded by hash (`*/results/stderr.sha256`); the
lists' long files are `xz -9`.

## Standard input and `-o -` (PR buster#4562, head `c91d4252`)

`io-stdout/` (`-c ... -o -`) and `io-stdin/` (`-x c -c - < file`), `run-compile.sh`. The objects are the plain `-c`'s
byte for byte (buster#4562's `tape_test_standard_streams` checks `-o -` against the file), so the code half is the
plain `-c`'s. Every command exited 0 on both sides, and both sides printed the same bytes.

| `-c ... -o -` | full (base) | tape (head) | change | cycles:u |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 131.41 ms | 15.53 ms | **-88.2%** | 592.9 M to 77.3 M |
| Lua's 33 units | 115.91 ms | 42.28 ms | **-63.5%** | 468.6 M to 158.7 M |
| musl's 1,355 units | 1,701.73 ms | 831.90 ms | **-51.1%** | 5,602 M to 2,429 M |
| 500 empty units | 135.31 ms | 68.40 ms | **-49.4%** | 200.6 M to 78.3 M |

| `-x c -c - < file` | full (base) | tape (head) | change | cycles:u |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 139.41 ms | 18.19 ms | **-87.0%** | 617.6 M to 76.3 M |
| Lua's 33 units | 117.66 ms | 42.82 ms | **-63.6%** | 472.7 M to 159.3 M |
| musl's 1,355 units | 1,738.85 ms | 855.98 ms | **-50.8%** | 5,625 M to 2,454 M |
| 500 empty units | 184.98 ms | 70.73 ms | **-61.8%** | 314.2 M to 81.8 M |

**G2**, the plain `-c sqlite3.c`, head against base: 174,513,919 against 174,513,629 instructions:u in the first run
(+290, +0.0002%), 174,512,395 against 174,512,104 in the second (+291); cycles:u 74.0 M against 74.7 M and 73.7 M
against 74.8 M.

## The refused options and the frame pointer (PR buster#4555, head `180892fe`)

`refused/`, `run.sh` with `-fno-omit-frame-pointer`: the only command that changes path in this slice (the refused
options' commands are refused before the gate on both sides). The census (`refused/results/census/summary.tsv`): the
tape path wrote `sqlite3.c`, 32 of Lua's 33 units (`ldump.c` leaves for `-Wsizeof-array-decay`, as from a plain `-c`)
and 1,264 of musl's 1,355; base wrote none by the path. Both sides printed the same bytes for every corpus.

**G1, the compile:**

| `-fno-omit-frame-pointer -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 129.36 ms | 15.79 ms | **-87.8%** |
| Lua's 33 units | 125.90 ms | 43.79 ms | **-65.2%** |
| musl's 1,355 units | 1,719.69 ms | 840.50 ms | **-51.1%** |
| 500 empty units | 188.59 ms | 69.13 ms | **-63.3%** |

**G1, the code: it holds.** Every output was the same (`refused/results/quality/`): speedtest1's verification hash,
each Lua script's output and the musl workload's checksum. With the option Tier 0's functions keep their frames too,
which the tape path's always have:

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 240.65 ms | 219.82 ms | **-8.7%** |
| the musl workload | 425.96 ms | 414.62 ms | **-2.7%** |
| Lua arithmetic / calls / closures | 60.89 / 34.27 / 94.17 ms | 51.12 / 29.91 / 82.05 ms | -16.0% / -12.7% / -12.9% |
| Lua strings / tables | 63.78 / 70.22 ms | 56.53 / 59.92 ms | -11.4% / -14.7% |

**G2:** 174,510,118 against 174,510,164 instructions:u (-46), cycles:u 73.9 M against 74.4 M.
