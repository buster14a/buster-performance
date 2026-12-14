# tcc, clang, gcc and buster's four paths on SQLite, Lua and musl (2026-11-30)

Compile speed and generated-code quality of nine configurations on the Ryzen 7 9700X (`benchpress`), asked for by
David on 2026-11-30: tcc; clang -O0 and -O3; gcc -O0 and -O3; buster's tape path (`--tape`), its direct path (the
default `-c`), its full pipeline with Tier 0 (`--no-direct`) and with Tier 1 (`--tier1`).

- buster: main `0d70e015c4e499a88c942d8fc73cbc2ebf795706`, `./build.sh --config Release` (CI's staged clang 23.1.4).
- tcc 0.9.28rc 2026-01-17 (sha256 `49e2d1af…`, the one CI pins), clang 23.1.1, gcc 16.2.1 20260810 (the host's).
- Every run was one hold of the 9700X's lock (`exclusive.sh`), pinned to CPU 2 (`taskset -c 2`), on tmpfs outputs.
  No other process was listed busy when any hold began.
- Every configuration compiles for its default target (baseline x86-64; no `-march`). buster is given no `-O`
  (its `-O` flags only set preprocessor macros).

## Inputs and flags

- **SQLite:** the CI corpus's `sqlite3.c` (sha256 `0a409f16…`, 3.53.2) with #136's flags
  (`-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE`). Compile time
  is `sqlite3.c` alone; the program timed is speedtest1 (`test/speedtest1.c` at ccc132c5) as one unity file with
  sqlite3.c, run with #136's options (`--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64
  --testset mix1`) from a fresh database on tmpfs.
- **Lua 5.4.8** (sha256 `4f18ddae…`): its 33 interpreter sources, `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`
  (tcc without `-std=gnu99`), each compiled to an object; run on the five scripts of the
  `tier1-reciprocal-141-2026-11-01` record (arithmetic, calls, closures, strings, tables).
- **musl:** the CI corpus's (Zig 0.14.1's copy), CI's 1,355 units (`src/*/*.c src/*/x86_64/*.c`) with CI's flags
  (`-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700` and its seven `-I`s). tcc failed 84 of them, so the
  "common" columns cover the 1,271 every configuration compiled. For code quality, each configuration's objects make
  a static `libc.a` (see below) linked with a workload (`scripts/musl-bench.c`, built by clang -O2) of musl's
  formatted output, `strtod`/`strtoul`, `qsort`, mallocng, string functions and regex.

## Compile time

Median of 5 timed rounds (3 for musl) after a warm-up round, each unit one process (`scripts/runlist.c`,
`posix_spawnp` and `waitpid`), wall time of the whole list; counters from `perf stat` over it (children included).

| config | sqlite3.c ms | Lua (33) ms | musl (1,355) ms | musl (1,271 common) ms |
|---|---:|---:|---:|---:|
| tcc | 41.7 | **61.5** | **919** (84 failed) | **889** |
| clang -O0 | 572.9 | 580.0 | 12,775 | 11,951 |
| clang -O3 | 9,130.6 | 2,081.1 | 17,329 | 16,374 |
| gcc -O0 | 1,980.8 | 860.6 | 9,371 | 8,811 |
| gcc -O3 | 19,537.8 | 4,095.9 | 15,656 | 14,979 |
| buster tape | **13.1** | 96.3 | 1,966 | 1,708 |
| buster direct | 17.7 | 71.8 | 1,469 | 1,268 |
| buster Tier 0 | 219.4 | 149.2 | 1,750 | 1,614 |
| buster Tier 1 | 729.5 | 386.0 | 2,125 | 1,973 |

Which buster path wrote each object (`.comment`): sqlite3.c by the tape path under `--tape` and by the direct path
under the default. Lua: the tape path took 12 of 33 units (the libraries and `lua.c`), the direct path 20 more, and
`lvm.c` went to the full pipeline under both. musl (common units): tape 409, direct 619, pipeline 243 under
`--tape`; direct 1,011, pipeline 260 by default. A unit the tape path leaves is compiled again by the next path, so
`--tape` is slower than the default on Lua and musl.

User cycles / instructions (millions), sqlite3.c: tape 64 / 158, direct 85 / 233, tcc 217 / 538, Tier 0 591 / 1,204,
clang -O0 3,073 / 6,650. musl spends a large share in the kernel (process start and exit): buster direct 3,538 M user
against 3,944 M kernel cycles, tcc 3,300 M / 1,518 M. Full tables: `9700x/summary.txt`.

## Code quality: run time

Median of 11 rounds after a warm-up round, every configuration's binary in each round, the order rotated by round.
Every build's output agreed: speedtest1's `--verify` hash (`1248168 a7fa3957…`), each Lua script's output, and the
musl workload's checksum (977155734192, glibc's too).

| config | speedtest1 ms | Lua, sum of 5 scripts ms | musl workload ms |
|---|---:|---:|---:|
| tcc | 271.8 | 388.2 | not built (84 units failed) |
| clang -O0 | 291.0 | 372.0 | 434.7 |
| clang -O3 | 130.5 | 165.9 | 244.8 |
| gcc -O0 | 357.4 | 348.6 | 427.6 |
| gcc -O3 | **126.0** | **161.4** | **233.5** |
| buster tape | 246.6 | 337.7 | 432.2 |
| buster direct | 273.5 | 341.9 | 427.1 |
| buster Tier 0 | 217.5 | 286.3 | 401.3 |
| buster Tier 1 | 146.1 | 182.7 | 340.3 |

Per Lua script (ms; clang -O3, gcc -O3, Tier 1, Tier 0, direct): arithmetic 32.1, 29.8, **28.8**, 57.0, 57.0;
calls 18.3, 19.3, 20.2, 31.9, 34.3; closures 46.5, 44.5, 51.7, 80.9, 101.0; strings 35.5, 36.0, 45.0, 59.3, 71.1;
tables 33.5, 31.8, 37.0, 57.2, 78.5. Instructions and IPC per program are in `9700x/summary.txt`.

## Code quality: size

Bytes of executable sections (`SHF_EXECINSTR`) summed over the objects (`scripts/sizes.sh`):

| config | sqlite3.o | Lua (33 objects) | musl (1,271 common) |
|---|---:|---:|---:|
| tcc | 1,254,666 | 304,533 | 694,416 |
| clang -O0 | 993,846 | 264,600 | 595,846 |
| clang -O3 | 1,137,899 | **208,219** | **402,943** |
| gcc -O0 | 1,049,660 | 266,114 | 566,243 |
| gcc -O3 | 1,308,227 | 263,438 | 470,801 |
| buster tape | **959,654** | 285,900 | 692,127 |
| buster direct | 1,253,275 | 299,320 | 734,164 |
| buster Tier 0 | 1,087,688 | 282,984 | 642,849 |
| buster Tier 1 | 1,402,088 | 278,968 | 536,608 |

## How the binaries were linked

- speedtest1 and Lua: linked by clang (`-lm`, Lua `-lm -ldl`), which is PIE by default here; tcc's objects are not
  position-independent, so tcc links its own builds (`run2.sh` relinked them after clang's link refused them).
- musl's static `libc.a` per configuration (`scripts/musl-link.sh`): its objects, an arch `.c` over the generic `.c`
  of its name, mallocng's six units (left out of CI's list) compiled by that configuration, and pieces shared by every
  configuration because Zig's copy leaves them out: the arch `.s` files present, assembled by clang;
  `scripts/musl-extra.s` (memcpy and memmove as `rep movsb`, musl's x87 `fabsl` and `fmodl`); musl 1.2.5's `crti`/`crtn`;
  `crt1.c` by clang -O2; gcc's `libgcc.a`. This host's clang and gcc enable the stack protector by default, and musl's
  start-up code runs before it can work (musl's Makefile builds that code with `-fno-stack-protector`): their first
  static builds crashed, so their musl objects were rebuilt for the run-time column with `-fno-stack-protector`
  (`run4.sh`); their compile-time rows are with the protector on, as CI's flags give.

## Caveats

- Single-core numbers only; buster's lanes and parallel builds were not measured.
- Compile time counts each unit as a separate process, so per-process start-up is included for every compiler
  (it dominates musl's small units).
- The musl workload measures musl's C code only where it is hot; `memcpy`/`memmove` are the shared assembly above.

## Files

- `scripts/`: the harness as run (`run.sh`, then `run2.sh`, `run3.sh` and `run4.sh` for the fixes above).
- `9700x/results/compile/CORPUS/CONFIG/`: each round's wall time, `perf stat` output and per-unit status and wall
  time (`status.N`: index, exit status, ns), round 1's stderr, and the hold's `ps`/load snapshots.
- `9700x/results/runtime/PROGRAM/`: each run's wall time and counters; `9700x/results/quality/`: links and output
  checks; `9700x/results/sizes.txt`, `musl-build.log`, `toolchains.txt`, `buster.commit`.
- `9700x/summary.txt`: `scripts/summarize.py 9700x/results`.
