# Index presumed file names in tape debug builds

A named C `#line` directive searched the tape’s debug-file rows backwards until it found the most recent matching spelling. A generated unit visiting 16,384 logical files three times inspected 402,694,145 rows. On the locked 9700X, its compilation fell from 659.663 to 15.342 ms. The entire ELF object matched the baseline. The marked SQLite amalgamation moved from 15.796 to 15.735 ms and its generated Lemon parser from 3.226 to 3.233 ms. [Compiler revision](https://github.com/buster14a/buster/commit/f12d47277e27551816030df12ccf70f2fd28d397)

The new lookup starts after a named directive encounters at least 16 debug-file rows. It uses the front end’s existing path hash, compares full file names and retains the newest matching row. An ordinary include always receives its own row, even when a preceding `#line` spelled its name. The index grows by powers of two, stays at most half full and stores 16-bit row numbers. The unmarked SQLite unit opened 84 physical files and allocated zero lookup slots. The two-name input also used zero slots.

## Work and correctness

| Input | Named searches | Base rows inspected | Candidate index probes, including growth | Candidate small-table rows |
| --- | ---: | ---: | ---: | ---: |
| SQLite with line directives | 741 | 18,621 | 1,721 | 89 |
| SQLite’s Lemon parser | 591 | 16,976 | 946 | 1 |
| 256 generated file names | 769 | 98,945 | 1,322 | 120 |
| 4,096 generated file names | 12,289 | 25,176,065 | 26,577 | 120 |
| 16,384 generated file names | 49,153 | 402,694,145 | 101,311 | 120 |

An instrumented candidate recorded every lookup, slot inspection and returned file index. An independent model replayed main’s reverse search over that exact sequence, verified every index and calculated its row count. The candidate counted both occupied and empty slot inspections, including all resizes. The 16,384-name workload finished with 65,536 slots (128 KiB live table). At the maximum supported file count the current table occupied 256 KiB. Previous tables remain in the front end’s bump arena through the end of the translation unit. [Full work census](work.tsv) · [Raw requests](requests.tsv.gz) · [Counting patch](counting.patch) · [Independent replay](count-lookups.py)

All eleven object pairs were byte-identical. They include SQLite with and without line directives, the real Lemon parser, four generated sizes, a plain compile, duplicate names across a real include, the last valid file row and the first overflow. The last case took the existing full fallback on both builds. On all four generated sizes, LLVM decoded exactly the ordered source file and line of each statement. The largest case checked all 49,152 pairs plus 61 independent execution seeds. In the duplicate-name case LLVM reported separate rows for a presumed file and a subsequently included physical header with the same path. Two following directives used the physical row, including after a resize. [Line oracle](check-rows.py) · [Duplicate-name oracle](check-shadow.py) · [Execution oracle](map-driver.c)

Both ordinary and instrumented compilers passed the repository’s 115 executable tape fixtures over four windows, 208 intentional refusals, 122 DWARF checks, seven GDB stops, nine SQLite CLI tests and four additional SQL scripts. A permanent debugger test reaches two equal-length colliding names after the index is built, inspects a local at the expected source line and checks all emitted rows. The sanitizer compiler reproduced the standalone eleven-pair replay. SQLite’s main speedtest checked the same verification hash from both native marked amalgamations.

## Locked Ryzen 7 9700X

| Compilation | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| sqlite-marked | 15.796 | 15.735 | 15.778 | 175,546,311 | 175,460,042 |
| lemon | 3.226 | 3.233 | 3.255 | 24,567,380 | 24,491,186 |
| map-2 | 0.523 | 0.527 | 0.541 | 663,913 | 664,236 |
| map-256 | 0.883 | 0.742 | 0.897 | 9,667,946 | 5,575,829 |
| map-4096 | 44.311 | 4.451 | 44.273 | 1,159,928,200 | 80,132,406 |
| map-16384 | 659.663 | 15.342 | 657.471 | 17,623,784,892 | 318,816,516 |
| sqlite-unmarked | 15.617 | 15.584 | 15.701 | 174,025,150 | 174,029,966 |
| plain-map-16384 | 13.336 | 13.364 | 13.436 | 289,523,980 | 289,524,096 |

The 4,096-name case was 9.96× as fast and the 16,384-name case 43.0×. SQLite’s marked build retired about 86 thousand fewer instructions, and Lemon retired about 76 thousand fewer. Their elapsed times were close to the A/A control. The large source built without debug information took 13.336 → 13.364 ms.

Both compilers were Release builds for znver5. Each build and observation acquired the host’s exclusive lock. Each workload had a warmup and 12 observations per side, in six counterbalanced orders repeated twice. The third compiler was a byte-identical base copy. The timer used CLOCK_MONOTONIC_RAW from fork through wait4, CPU 2, performance governor. Cycles and instructions cover the timer and its child in user space. All 312 timed compiles wrote a fresh tmpfs file and checked its SHA-256. All 16 native reference objects also matched the independent replay byte for byte. [Sample data](benchpress/samples.tsv) · [Raw counters and hashes](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Artifact hashes](benchpress/artifacts.tsv) · [Timer](benchpress/timed-child.c)

## Replay

Use Buster base `a86d7d8aaef9a7c14763f084865cd48491c21cd7`, candidate `f12d47277e27551816030df12ccf70f2fd28d397`, pinned Clang 23.1.4 and the project’s frozen preprocessor-391e729af658 corpus. Build SQLite revision `ccc132c5be20ab5c755c97a08d06b1b592fef330` out of tree. Its original amalgamator produces 843 standard `#line` directives naming 154 files, including inactive configurations. Its Lemon-generated parser has 591 such directives. The marked amalgamation’s SHA-256 is `c969d91139c6ea80f0c72046253609aee5177e7b2e3f927a0dae6ae50db464e6`. The input manifest verifies every staged upstream file. [SQLite revision](https://github.com/sqlite/sqlite/tree/ccc132c5be20ab5c755c97a08d06b1b592fef330) · [Manifest](inputs.sha256) · [Replay script](replay.sh)

```sh
cd /absolute/sqlite-build
/absolute/sqlite-src/configure --disable-shared
make -j3 sqlite3.c
tclsh /absolute/sqlite-src/tool/mksqlite3c.tcl --linemacros=1

cd /absolute/measurement-directory
BASE=/absolute/base/build/compiler HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/toolchain/bin/clang LLVM_DWARFDUMP=/absolute/toolchain/bin/llvm-dwarfdump \
BUSTER_FROZEN_CORPUS=/absolute/corpus SQLITE_BUILD=/absolute/sqlite-build \
DEBUG_INPUTS=/tmp/buster-debug-names-6b10a339 OUTPUT_DIR=/tmp/buster-debug-files-replay bash replay.sh
```

`DEBUG_INPUTS` is recorded as the DWARF compilation directory. Both hosts used the path shown. A different path still reproduces base/candidate equality.

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
