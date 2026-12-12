# wavefront-engine at 20e433ba: where one Zen 5 thread's capacity goes

Measurements behind a review of `origin/wavefront-engine`
(`20e433baa1631ed631d33e6b99ef416a580b9674`, "Wavefront Phase E") against the
throughput ceiling of one hardware thread, and against the "Wavefront v2" plan
(R0 to R5) written for it. Taken 2026-12-12 on the Ryzen 7 9700X (`benchpress`),
`taskset -c 2`, each run under `exclusive.sh`, Linux 6.18.50-2-lts, governor
`performance`, boost on, THP `always`.

- Compiler: `clang -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror
  -Isrc tools/wavefront/wf_driver.c -lm` with the staged Clang 23.1.4
  (`scripts/build.sh`); binary SHA-256 `8135840a1bf609bb…`.
- Input: `sqlite3.c` 3.53.2 (9,507,037 bytes, SHA-256 `0a409f1633283fa3…`) from
  `/var/lib/buster-9700x/corpora/preprocessor-391e729af658`, default flags,
  host system headers; RAD Debugger `raddbg_main.c` at `5b0d5f6`; Lua 5.4.8
  (33 units, batch).
- "Warm" is the driver's `--bench-warm N`: one process, N timed compiles after
  one untimed; per-compile counters are the totals over N + 1.

## sqlite3.c, one warm compile

| | value |
| --- | ---: |
| wall | 10.53 to 10.60 ms (0.90 GB/s) |
| user cycles | 57.4 M |
| instructions | 126.0 M (IPC 2.19) |
| retired ops | 113.9 M (1.98 per cycle of 8 dispatch slots) |
| ops dispatched | 176.3 M (35% never retire); 13% from the x86 decoder |
| op-cache miss rate | 21% of accesses |
| cycles with the op queue empty | 20.1 M (35%) |
| branch mispredicts | 857 K (1.26 per output token) |
| L1I refills from L2 (`ic_cache_fill_l2`) | 2.37 M (3.5 per output token) |
| L1D misses / L2 misses | 1.06 M / 275 K |
| slots: retiring / front-end bound / bad speculation / back-end bound | 24.7% / 51.1% (36.0 latency, 14.6 bandwidth) / about 13.7% / 10.5% |

Stages (ms): read 0.065, lex 2.12, intern 0.90, pp 1.75, struct 0.052,
lower+encode 5.53, elf+write 0.11. 681,548 output tokens, 267,420 identifiers,
2,602 functions, 319,718 micro-ops, 1,567,457 bytes of `.text`.

| part | cycles | instructions | IPC | mispredicts | L1I refills |
| --- | ---: | ---: | ---: | ---: | ---: |
| front (`--bench-front`: lex, intern, pp, struct) | 24.8 M | 67.0 M | 2.70 | 283 K | 271 K |
| back (the difference: lower, encode, ELF) | 32.6 M | 59.0 M | 1.81 | 574 K | 2.10 M |

The back end costs 102 cycles, 185 instructions, 1.8 mispredicts and 6.6 L1I
refills per emitted micro-op.

Per source file of the engine (`9700x/sqlite-profile-by-file-and-footprint.txt`):
`c_wavefront_lower.c` has 47.8% of cycles, 56.7% of mispredicts and 75.8% of
L1I refills; `pp` 18.3%, `lex` 16.4%, `intern` 9.4%, `encode` 3.5%.

Code footprint (`9700x/sqlite-64-byte-line-footprint.txt`): the sampled cycles
touch at least 2,283 distinct 64-byte lines of `.text` (143 KB); 80% of cycles
need 45 KB of lines, 90% need 70 KB, 95% need 92 KB. L1I holds 32 KB. By
function, the top 20 (67% of cycles) are 98 KB of code.

Cold process (`-c`, 7 runs): 12.1 ms task-clock, 60.1 M user and 9.1 M kernel
cycles, 1,059 page faults, 795 system calls (about 171 files each opened, statted,
read and closed). `clear_page_erms` is 13.7% of the kernel cycles.

## Other inputs (warm)

| input | wall | cycles | IPC | retiring | front-end bound | back-end bound |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| preprocessed `sqlite3.i` (2,797,074 bytes, 706,573 tokens) | 6.56 ms | 35.8 M | 2.31 | | | |
| RAD `raddbg_main.c` | 42.7 ms | 229.7 M | 3.55 | 38.9% | 33.2% | 20.6% |
| Lua 5.4.8, 33 units, batch | 15.0 ms | 82.3 M | 2.47 | 27.4% | 48.0% | 11.1% |

`sqlite3.i` stages (ms): lex 0.255, intern 0.83, pp 0.005, struct 0.053,
lower+encode 5.27. Token lexing of clean text runs at 11 GB/s; on the raw file
3.97 ms (38%) is comments, directives, inactive regions, headers and macros.

## Two premises of the v2 plan, tested

**R1, a 4,096-token tile "locked in L1D".** `base_target` in
`wf_compile_memory` built at four values, 21 compiles each, two rounds
(`scripts/m5.sh`, `9700x/m5.txt`):

| `base_target` | wall (ms) | cycles | L1D misses | L1I refills |
| ---: | ---: | ---: | ---: | ---: |
| 4,096 | 10.56, 10.63 | 57.2 M, 57.5 M | 1.02 M | 2.57 M, 2.64 M |
| 8,192 | 10.59, 10.54 | 57.3 M, 56.9 M | 1.05 M | 2.51 M, 2.49 M |
| 24,576 (the branch) | 10.49 | 56.7 M | 1.06 M | 2.39 M |
| 49,152 | 10.41, 10.44 | 56.3 M, 56.4 M | 1.06 M | 2.36 M, 2.37 M |

The small tile is about 1% slower: L1D misses fall 4% and L1I refills rise 7
to 10%.

**R4, "about 90% of statements take the vector path".** A census of
`sqlite3.i`'s function bodies (`scripts/census.py`,
`census/sqlite3-statement-census.txt`; a regex tokenizer and a small
expression parser, so the shares are approximate): 2,608 bodies hold 549,907
tokens (77.9% of all) in 72,980 statement slices (7.5 tokens each).

| which statements stay on the vector path | slices | body tokens |
| --- | ---: | ---: |
| R4 as written: none of `&& \|\| ?: sizeof`, strings, 64-bit or float literals, casts, indexing, nested calls; one member hop; braced `if` only; height at most 4 | 63.2% | 38.3% |
| the same with casts, indexing, unbraced `if`, `break` and no height cap | 79.5% | 59.7% |
| the plan's stretch R6: also `&& \|\|`, `for` and `while` heads, any member chain | 87.6% | 76.8% |
| also nested calls, strings and 64-bit literals | 92.2% | 85.7% |

## The object depends on the tile size

The four builds above write four different objects (319,718 to 319,750
micro-ops). Two builds made in a cloud container (`-O1 -march=native`,
`base_target` 24,576 and 4,096) compiling `sqlite3.i` differ in 26 of 2,602
functions (`tile-size/`). Every first difference is a register saved around a
call: a different register, or a save present in one build only. The saved
registers include `rbp`, `rsp`, `rcx` and `r11`, which are outside the
expression pool (`BUSTER_WF_TREE_REG_MASK`). The cause was not traced.

Traced since (buster#4961): the nested-run lowering pushed label words on the
value stack, and the live-register scans read their low bits as registers.
The baseline `5adbe647b` keeps those words in `sc_meta[32]`, and M0's `tile`
gate reads identical objects at 4,096, 24,576 and 49,152 tokens.

## Recounts for the reviews of buster#4961 (added 2026-12-12)

Three reviews of the issue and of its amendment were checked against this
record, the A/B record (`../wavefront-vs-tape-2026-12-12/`) and M0's
(`../wavefront-m0-2026-12-12/`). `recount/recount.py` holds the four counts and
`recount/*.txt` their output. Nothing here was run on the 9700X; `sqlite3.c`
was read from it for the slash scan.

### The clock, and what the cold figures above were

`9700x/m1.txt`, the warm loop of 21 compiles: 1,240.9 M cycles (user and
kernel; six readings within 0.2%, from groups that ran a quarter to a half of
the time) in 213.7 ms of user and 10.0 ms of system time. That is
**5.55 GHz**. The issue's ladder first converted cycles at 5.42 GHz, which is
57.4 M user cycles over 10.59 ms of elapsed time: a ratio that folds in the
1.88 M kernel cycles of a warm compile (39.49 M over 21), not the clock.

This record's cold counters were multiplexed too. The same process in three
records, `sqlite3.c`, `-c` to `/dev/shm`:

| | here, `20e433ba` | the A/B record, `20e433ba` | M0's record, `4c2484d6b`, static driver |
| --- | ---: | ---: | ---: |
| counters' running share | 75% | 100% (below) | 100% (below) |
| user cycles | 58.8 and 60.1 M | 58.9 M | 55.8 to 56.5 M |
| kernel cycles | 9.1 M | 7.5 M | 7.1 to 7.5 M |
| instructions | 125.5 M | 126.2 M | 113.4 M |
| mispredicts | 923 K | 880 K | 870 to 874 K |
| task clock | 12.14 ms | 11.97 ms | 11.35 to 11.63 ms |
| elapsed, a fresh `taskset` inside the timer | 12.93 to 13.30 ms, with two `date` processes | 12.64 ms | 11.98 to 12.15 ms |
| a warm compile's user cycles | 57.4 M (about 83% running) | | 55.4 M (100%) |

So the 9.1 M kernel figure and the 60.1 M user figure above are over-reads.
A cold process spends 1.5 M more user cycles than a warm compile at
`20e433ba` (58.9 against 57.4) and 0.4 to 1.1 M more at M0, on the same
instructions. `perf stat`'s own elapsed time here, with `perf` pinned and no
launcher in the timed child, was 11.92 and 12.23 ms: the launcher is 0.7 to
0.9 ms of the other elapsed figures.

### The running share in the A/B and M0 receipts

`bench_ab.py` takes the fifth field of `perf stat -r N -x,` as the share of
time a counter ran. When runs repeat, perf prints its noise field before the
running time and the share (`tools/perf/util/stat-display.c` at v6.18:
`print_noise`, then `print_running`), so that field is the running time in
nanoseconds and the harness's "under 99.5%" test could not fail.
`recount/perf-receipts.txt`:

- All 1,110 `run_pct` values of the A/B record are nanoseconds, and 590 of
  the 680 in M0's four receipts; the other 90 are passes run once, where the
  field is the share, and read 100.0.
- In each of the 222 and 136 passes every event has the same running time.
  Half of the passes hold `task-clock` and `page-faults`, software events that
  always run, so the hardware counters beside them ran the whole time. The
  cache passes hold no software event; their events' times equal one another.

M0's per-stage counters do not go through this reader: `wf_driver.c` reads
time enabled and time running from `perf_event_open` and fails under 99.5%.

### Slice interiors and streams

`recount/interiors-and-streams.txt`, on clang's preprocessed text. The review
counted the engine's own stream at `5adbe647b` on other headers (in
parentheses).

| | here | (the review) |
| --- | ---: | ---: |
| body tokens with outer braces | 555,123 | (555,906) |
| nonempty interiors between `;`, `{` and `}` | 60,052 | (60,045) |
| of at most 64 tokens, and the tokens they hold | 59,948; 465,340 | (59,932; 465,427) |
| longer, and the functions that hold them | 104 in 46 | (113 in 51) |
| one interior a 64-token window: occupancy | 12.1% | (12.1%) |
| consecutive interiors packed: windows, occupancy | 9,358; 77.7% | (9,364; 77.7%) |
| two streams at a 24,576-token tile: occupancy | 89.0% | (92.6%) |
| four streams; four with the largest function first | 68.4%; 73.2% | (71.3%; 74.9%) |
| four win under this many two-stream rounds | 1.54 | (1.54) |

M0's census on the 9700X counts 549,647 body tokens without the outer braces
(549,907 here), so "about 531 K" in the issue's first version was wrong: it
applied this text's body share to the engine's token total.

### Operators in bodies, against M0's recorded events

`recount/operators-in-bodies.txt` against `census_sqlite3.txt` in M0's record.
M0's recording holds 61,719 events for 549,647 body tokens. Its engine emits 9
of the recorder's 27 kinds; none is a leaf, a `?:` or a control record.

| in `sqlite3.c`'s bodies | tokens here | M0's events |
| --- | ---: | ---: |
| calls | 13,784 | 13,595 |
| assignment operators (initializers too) | 21,516 | 18,882 |
| `->` and `.` (designators too) | 24,231 and 7,727 | 10,588 |
| `[` (declarators too) | 6,941 | 384 |
| `&&` and `\|\|` | 2,364 and 997 | 243 and 259 |
| `?` | 630 | 0 |
| `/ % << >> < > <= >= == != \| ^` | 13,881 | 10,575 for every binary operator |
| `if` and `return` | 10,714 and 4,238 | 0 |

### Comments and slashes in `sqlite3.c`

`recount/slashes.txt`: 32,270 comment starts holding 4,211,266 bytes (44.3% of
the file), in active and skipped text alike; 440 slashes outside comments,
literals and directive lines, and 46 in directive lines.

## Files

- `scripts/`: the build, the lock wrapper, the five measurement scripts
  (`m1.sh` to `m5.sh`) and the three analysis scripts.
- `9700x/m1.txt`, `m2.txt`, `m3.txt`, `m5.txt`: the scripts' output, with the
  load and busiest processes at each hold's start and end.
- `9700x/*-by-symbol.txt`: `perf report --sort symbol` of user cycles,
  retired mispredicted branches and L1I refills for `sqlite3.c`, user cycles
  for `raddbg_main.c` and the Lua batch, and kernel cycles of 15 cold compiles.
- `census/`, `tile-size/`: the census output and the differing functions.
- `recount/`: `recount.py` and its four outputs (interiors and streams,
  operators in bodies, the receipts' running times, slashes).

Not kept: the `perf.data` files and the binaries (in
`~/buster-fast-bench/wf-review-claude/` on benchpress), and `sqlite3.i`
(`clang -E -P -I$CORPUS/sqlite sqlite3.c` with the staged Clang; SHA-256 in
`census/sqlite3.i.sha256`).
