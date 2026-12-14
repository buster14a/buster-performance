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

## `-fcommon` and `-fvisibility=` (PR buster#4570)

`layout-common/` (head `b839cd89`) and `layout-visibility2/` (head `a34c12f6`), `run.sh` with `-fcommon` and with
`-fvisibility=hidden`. Both heads are before the G2 fixes (above), which change only the symbol writer's loop and
the plain path; the objects are the same. The census: the tape path wrote `sqlite3.c`, 32 of Lua's 33 units and
1,264 of musl's 1,355 with either option; base none. The outputs were the same on both sides.

| `-fcommon -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 132.19 ms | 15.71 ms | **-88.1%** |
| Lua's 33 units | 117.30 ms | 42.59 ms | **-63.7%** |
| musl's 1,355 units | 1,727.00 ms | 843.59 ms | **-51.2%** |
| 500 empty units | 189.65 ms | 70.64 ms | **-62.8%** |

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 216.41 ms | 219.88 ms | +1.6% |
| the musl workload | 401.03 ms | 410.04 ms | +2.2% |
| Lua `arithmetic` | 57.48 ms | 50.73 ms | -11.7% |
| Lua `calls` | 32.27 ms | 31.01 ms | -3.9% |
| Lua `closures` | 81.01 ms | 82.32 ms | +1.6% |
| Lua `strings` | 60.39 ms | 56.30 ms | -6.8% |
| Lua `tables` | 57.88 ms | 59.69 ms | +3.1% |


| `-fvisibility=hidden -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 114.86 ms | 15.54 ms | **-86.5%** |
| Lua's 33 units | 120.19 ms | 38.72 ms | **-67.8%** |
| musl's 1,355 units | 1,563.29 ms | 733.22 ms | **-53.1%** |
| 500 empty units | 136.99 ms | 69.58 ms | **-49.2%** |

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 216.19 ms | 220.76 ms | +2.1% |
| the musl workload | 400.57 ms | 409.60 ms | +2.3% |
| Lua `arithmetic` | 57.64 ms | 50.76 ms | -11.9% |
| Lua `calls` | 32.57 ms | 30.30 ms | -7.0% |
| Lua `closures` | 80.78 ms | 83.80 ms | +3.7% |
| Lua `strings` | 76.98 ms | 56.89 ms | -26.1% |
| Lua `tables` | 57.57 ms | 59.56 ms | +3.5% |

**G2:** +71 K in these runs (174,581,987 against 174,510,716; 174,582,554 against 174,511,545); +4.5 K at `5602716a` (above).

## `-fcf-protection` (PR buster#4576)

`cet/`, `run.sh` with `-fcf-protection` (head `40a4a069`, before the G2 fixes, whose objects are the same). The census:
the tape path wrote `sqlite3.c`, 30 of Lua's 33 units and 1,263 of musl's 1,355. Under the option a body that calls
setjmp's family leaves (`ldo.c`, musl's `timer_create.c`: clang puts an endbr64 after each such call), and so does an
indirect goto (`lvm.c`), whose labels would each need one; `ldump.c` leaves as from a plain `-c`. The outputs were the
same on both sides.

| `-fcf-protection -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 136.23 ms | 15.99 ms | **-88.3%** |
| Lua's 33 units | 113.86 ms | 57.36 ms | **-49.6%** |
| musl's 1,355 units | 1,725.99 ms | 875.74 ms | **-49.3%** |
| 500 empty units | 139.18 ms | 72.59 ms | **-47.8%** |

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 217.70 ms | 219.41 ms | +0.8% |
| the musl workload | 397.84 ms | 411.31 ms | +3.4% |
| Lua `arithmetic` | 57.30 ms | 57.27 ms | -0.1% |
| Lua `calls` | 32.15 ms | 32.50 ms | +1.1% |
| Lua `closures` | 88.13 ms | 88.32 ms | +0.2% |
| Lua `strings` | 58.62 ms | 58.23 ms | -0.7% |
| Lua `tables` | 58.41 ms | 63.20 ms | +8.2% |

**G2:** +51 K in this run (174,561,246 against 174,510,166); +12.7 K at `4ab8be87` (above).

## `-fstack-protector` (PR buster#4578)

`ssp/`, `run.sh` with `-fstack-protector-strong` (head `f5eb4d5c`, before `15e95ad9`, after which -strong also guards a
function that takes a local's address, as clang's does, and before the G2 fixes). The census: the tape path wrote
`sqlite3.c`, 32 of Lua's 33 units and 1,264 of musl's 1,355. **The musl workload is not a measurement here**: built
with the option its static program dumps core at its start on both sides (0.56 ms), as musl's own startup code must be
built without the protector (it runs before the canary is set); `ssp/results/quality/musl-build.log`. The other
outputs were the same on both sides.

| `-fstack-protector-strong -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 134.70 ms | 15.88 ms | **-88.2%** |
| Lua's 33 units | 117.25 ms | 42.68 ms | **-63.6%** |
| musl's 1,355 units | 1,700.71 ms | 827.75 ms | **-51.3%** |
| 500 empty units | 184.37 ms | 67.56 ms | **-63.4%** |

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 219.77 ms | 225.81 ms | +2.7% |
| Lua `arithmetic` | 57.31 ms | 50.48 ms | -11.9% |
| Lua `calls` | 32.15 ms | 29.35 ms | -8.7% |
| Lua `closures` | 81.59 ms | 84.27 ms | +3.3% |
| Lua `strings` | 59.58 ms | 59.78 ms | +0.3% |
| Lua `tables` | 57.68 ms | 62.30 ms | +8.0% |

**G2:** +94 K in this run (174,604,921 against 174,510,544); +40.7 K at `9d8eab34` (above).

## `-fpatchable-function-entry=` (PR buster#4582, stacked on buster#4576)

`patchable/`, `run.sh` with `-fpatchable-function-entry=3,1` (head `3533d89b`, before the rebase onto the G2 fixes of
buster#4576). The census: the tape path wrote `sqlite3.c`, 32 of Lua's 33 units and 1,264 of musl's 1,355. The
outputs were the same on both sides.

| `-fpatchable-function-entry=3,1 -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 135.76 ms | 16.04 ms | **-88.2%** |
| Lua's 33 units | 120.90 ms | 38.95 ms | **-67.8%** |
| musl's 1,355 units | 1,564.06 ms | 730.47 ms | **-53.3%** |
| 500 empty units | 131.23 ms | 68.51 ms | **-47.8%** |

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 220.75 ms | 220.70 ms | -0.0% |
| the musl workload | 399.85 ms | 410.53 ms | +2.7% |
| Lua `arithmetic` | 57.34 ms | 50.79 ms | -11.4% |
| Lua `calls` | 32.24 ms | 29.47 ms | -8.6% |
| Lua `closures` | 86.82 ms | 84.85 ms | -2.3% |
| Lua `strings` | 60.00 ms | 59.08 ms | -1.5% |
| Lua `tables` | 59.71 ms | 62.48 ms | +4.6% |

**G2:** +68 K in this run (174,578,522 against 174,510,098, with `-fcf-protection`'s of the time); by the method above
at `b8712488`, on `4ab8be87`: 174,413,142, **+51,470** over the base, +38,776 over `-fcf-protection`'s head: two tests a
function (the nops before its symbol, and what is before its `push rbp`), as `-fcf-protection`'s and the stack
protector's, which one shared test a function would replace.

## Stack-clash protection (PR buster#4580, head `ee5c83dc`)

`clash/`, `run.sh` with `-fstack-clash-protection`. A function whose frame is a page or more probes it a page at a
time; none of the workloads' hot functions has such a frame, so the code is the plain `-c`'s but for those. The
census (`clash/results/census/summary.tsv`): the tape path wrote `sqlite3.c`, 32 of Lua's 33 units and 1,264 of
musl's 1,355, as from a plain `-c`; base wrote none by the path.

| `-fstack-clash-protection -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 132.18 ms | 15.96 ms | **-87.9%** |
| Lua's 33 units | 114.41 ms | 40.87 ms | **-64.3%** |
| musl's 1,355 units | 1,564.98 ms | 732.44 ms | **-53.2%** |
| 500 empty units | 137.07 ms | 83.95 ms | **-38.8%** |

**The code:** speedtest1's hash, each Lua script's output and the musl workload's checksum were the same on both
sides. As every slice's here, the tape path's code against Tier 0's waits on homes (buster#3820):

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 218.13 ms | 222.52 ms | +2.0% |
| the musl workload | 398.84 ms | 409.56 ms | +2.7% |
| Lua arithmetic / calls / closures | 57.33 / 32.45 / 80.35 ms | 50.74 / 30.76 / 82.37 ms | -11.5% / -5.2% / +2.5% |
| Lua strings / tables | 58.98 / 58.46 ms | 57.43 / 60.76 ms | -2.6% / +3.9% |

**G2:** 174,515,498 against 174,510,153 instructions:u (+5,345, +0.003%).

## GNU's inline semantics (PR buster#4581, head `622cd0c4`)

`c89/`, `run.sh` with `-fgnu89-inline` (the directory's name is the slice's; `-std=c89` itself changes what the
workloads' sources mean, and sqlite's, Lua's and musl's are C99). The census: the tape path wrote `sqlite3.c`, 32 of
Lua's 33 units and 1,264 of musl's 1,355; base none.

| `-fgnu89-inline -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 131.33 ms | 15.91 ms | **-87.9%** |
| Lua's 33 units | 114.67 ms | 44.12 ms | **-61.5%** |
| musl's 1,355 units | 1,546.37 ms | 722.36 ms | **-53.3%** |
| 500 empty units | 182.99 ms | 80.71 ms | **-55.9%** |

**The code:** the outputs were the same on both sides.

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 216.13 ms | 220.19 ms | +1.9% |
| the musl workload | 400.81 ms | 410.61 ms | +2.4% |
| Lua arithmetic / calls / closures | 57.30 / 32.25 / 81.20 ms | 50.73 / 29.50 / 82.20 ms | -11.5% / -8.5% / +1.2% |
| Lua strings / tables | 59.54 / 58.45 ms | 56.16 / 62.06 ms | -5.7% / +6.2% |

**G2:** 174,511,247 against 174,510,152 instructions:u (+1,095, +0.001%).

## `-H` (PR buster#4583, head `8ac9c646`)

`includes/`, `run-compile.sh` with `-H`: the option changes what the driver prints, not the object, so the compile
half. Both sides printed the same bytes for every corpus (`includes/results/stderr.sha256`: one hash for `sqlite3.c`,
one for Lua's units and one for musl's, the same on both sides; the empty unit prints nothing).

| `-H -c` | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 132.85 ms | 15.86 ms | **-88.1%** |
| Lua's 33 units | 137.06 ms | 40.44 ms | **-70.5%** |
| musl's 1,355 units | 1,719.66 ms | 842.17 ms | **-51.0%** |
| 500 empty units | 137.11 ms | 70.58 ms | **-48.5%** |

**G2:** 174,507,142 against 174,511,587 instructions:u (-4,445, -0.003%).

## G2 after the slices' first runs: what moved the plain compile and the fixes

The first runs found four slices that moved G2 by tens of thousands of instructions: `-fcommon`/`-fvisibility`,
`-fcf-protection`, `-fstack-protector` and `-fpatchable-function-entry` (stacked on `-fcf-protection`). As
buster#4499's record did, each was taken apart and changed; #4499 left 3.9 K.

**Method** (`scripts/exp.sh`, `scripts/count.sh`; the counts in `g2-experiments.tsv`, each variant's patch against its head in `g2-patches/`): a tree of the slice's head with
a patch, its own Release build, and twelve runs of the plain `-c sqlite3.c` alone under `perf stat` (no `runlist`, so
its counts are ~150 K under the series'), the median of the last eleven, each step under the lock. The base by the
same method: **174,361,672**. A variant takes one of the slice's changes out (measurement only, not a correct
compiler) and shows what that change cost. Sampling profiles were tried first and given up: at a fixed period the
deterministic compile is sampled at the same places every run, and both a fixed period and the frequency mode moved
thousands of samples among functions the slices don't touch.

| slice | first head | its count | the fix | fixed head | its count |
| --- | --- | ---: | --- | --- | ---: |
| `-fcommon`, `-fvisibility` | `fda5fa2e` | +41,678 | the symbol writer's loop as the base's, a pass after it for the two options | `5602716a` | **+4,480** |
| `-fcf-protection` | `c7a4ba4c` | +28,744 | the FDEs' tail from its constant again, their advance a pass under the option; no census store, a scan of the body under the option | `4ab8be87` | **+12,694** |
| `-fstack-protector` | `15e95ad9` | +98,665 | a declaration's look in its rare branch, the function's start and end one test each, the returns' places from the arena | `9d8eab34` | **+40,731** |

What each piece cost, by the variants (from the first fix's head):

| variant | count | what it took out | saved |
| --- | ---: | --- | ---: |
| `cet1` | 174,383,227 | (the FDE tail's fix alone) | |
| `cetA` | 174,374,371 | the census's store of setjmp's family | 8,856 |
| `cetB` | 174,377,041 | the prologue's endbr64 branch | 6,186 |
| `cetC` | 174,382,286 | the switch's notrack | 941 |
| `ssp1` | 174,441,606 | (the arena's places, the start's work in the branch) | |
| `sspD` | 174,440,636 | the addressed local's store | 970 |
| `sspE` | 174,410,958 | the declarations' look at the type | 30,648 |
| `sspG` | 174,401,486 | the function's start and end | 40,120 |

**What is left** is the tests themselves, once a function (2,674 in `sqlite3.c`), a return (5,404) or a local's
declaration: `-fcf-protection`'s prologue test (~6 K) and ~6 K the variants don't place, and `-fstack-protector`'s
tests at each function's start and end, each return and each declaration's branch. Each option's test is one load,
compare and branch; to go further the options would share one test a function (a byte of the unit's per-function
options, read once at the start and once at the end), which is a change across the slices.

### The alignment gap (PR buster#4606)

`-fpatchable-function-entry`'s +38.8 K over `-fcf-protection`'s head was 14.5 instructions a function, more than its
two tests. The loop it sits after, which filled each function's alignment gap with int3 a byte at a time, was the
larger part: `align0` (main `24439e29` with the gap written in one 16-byte store, buster#4606) is **174,209,958**,
151,714 under the base; `patch2` (`b8712488` with the same store) is 174,242,239, +32,281 over `align0`, of which
`-fcf-protection`'s is ~12.7 K. The store is its own pull request, so that no slice's count hides behind it.
