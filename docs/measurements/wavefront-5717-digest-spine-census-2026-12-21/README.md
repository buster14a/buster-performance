# Preprocessor as file digests and a directive spine: prototype and census (buster#5717)

- **Issue:** [buster14a/buster#5717](https://github.com/buster14a/buster/issues/5717), part of [#4961](https://github.com/buster14a/buster/issues/4961); it amends pass 0 of [#5265](https://github.com/buster14a/buster/issues/5265). Design: `docs/preprocessor-digest-spine.md` in buster.
- **Records checked first, not re-measured:** [`wavefront-moonshot-b-census-2026-12-17`](../wavefront-moonshot-b-census-2026-12-17) (#5265's serial directives-only pass and the stock stage cycles) and [`wavefront-5490-lex-directives-census-2026-12-18`](../wavefront-5490-lex-directives-census-2026-12-18) (the engine's directive handlers). Their numbers are quoted below as theirs.
- **What was run:** `scripts/ppspine.c`, a standalone prototype of the two ordered-or-not halves of directive processing (SHA-256 `c5fc00a8488212f91f5954aecf8873acb5c80f2ae86050122f635e3cd4de9ea6`). No engine code was changed or built.
- **Host:** Ryzen 7 9700X (`benchpress`), Linux `6.18.50-2-lts`, pinned CI clang 23.1.4, `-O2 -g -march=znver5`, timed runs on CPU 2 (`taskset -c 2`). Build, validation, census and timing each ran in their own hold of `exclusive.sh` (`scripts/benchpress.sh STEP`). Inputs: the corpora of `~/buster-fast-bench/5270-agy/inputs` with CI's flags (`scripts/census.sh`).
- **Counters:** user cycles, instructions and branch misses of the thread, read in process around each phase (`perf_event_open`), the best of 21 repetitions. Files are in memory and include resolution is a cached lookup, so no phase does file system work.

## The split that is measured

| layer | reads | order | does |
| --- | --- | --- | --- |
| **digest** | one file's bytes | none | AVX-512 masks a 64-byte block; a directive table (kind, logical line, conditional links, names interned) from the lines the masks select |
| **spine** | digests | the unit's ordered pass | includes, conditionals, `#define` and `#undef` against a macro store; a step per directive event; tokenizes the operands it reads, and no text line |
| text (censused, not built) | an active text run and the store as of its position | none between runs | lexing, names, expansion |

The prototype is not a preprocessor: it expands directive operands and never text. The text side is a census (identifiers, macro uses, invocations, templates).

## Validation

- **Against clang** (`census.sh validate`): the final macro table (`-dM -E`, compared without whitespace) and the list of entered headers (`-H`) are equal on every unit: `sqlite3` 1 of 1, `raddbg` 1, `radbin` 1, `lnk` 1, `lua33` 33 of 33 on the 9700X (`results/*/validate.txt`); `musl1336` 1,336 of 1,336 and `lua33` again in a cloud container with clang 23.1.8 (`results/container-validate.log`). `__has_include` and the other `__has_*` queries are answered by the same clang (`results/*/has.db`); `__FLT_EVAL_METHOD__`, which clang defines but does not list, is added.
- **Digest against a reference** (`--verify-digest`): a byte-at-a-time scanner written separately gives the same directive table on every file: 3,759 files, 0 failures.
- **Digest from pieces** (`--verify-chunks 65536` and `4096`): each file cut at arbitrary offsets moved to the next newline, each piece scanned without its left context under both starting states (in code, inside a block comment), the pieces joined left to right: the same table, 0 failures at both sizes.

## Timing

| | distinct bytes | lines | lines scalar code touches | directives in the tables | spine events | masks, M cycles (cycles, instructions a byte) | digest, M cycles (cycles, instructions a byte; mispredicts a directive) | spine tokenizing operands, M cycles (cycles, instructions, mispredicts an event) | spine with operand tokens kept, M cycles (the same) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 10,218,149 | 290,107 | 31,104 (10.7%) | 21,133 | 15,855 | 3.45 (0.338, 1.71) | 9.57 (0.937, 3.06; 4.20) | 5.16 (326, 1016, 2.96) | 2.56 (162, 505, 1.45) |
| `raddbg` | 32,363,260 | 444,083 | 45,312 (10.2%) | 41,537 | 42,747 | 13.41 (0.414, 1.71) | 23.92 (0.739, 2.51; 2.64) | 11.00 (257, 664, 1.76) | 6.25 (146, 415, 0.96) |
| `radbin` | 7,068,706 | 194,436 | 23,384 (12.0%) | 21,910 | 19,793 | 2.41 (0.341, 1.72) | 7.22 (1.022, 3.47; 2.88) | 6.20 (313, 941, 2.66) | 3.40 (172, 528, 1.33) |
| `lnk` | 7,965,868 | 217,231 | 23,800 (11.0%) | 22,328 | 20,435 | 2.74 (0.344, 1.72) | 7.67 (0.963, 3.31; 2.90) | 6.59 (322, 967, 2.66) | 3.64 (178, 548, 1.32) |
| `lua33` | 1,516,685 | 48,685 | 11,771 (24.2%) | 10,058 | 126,720 | 0.53 (0.351, 1.74) | 2.81 (1.851, 5.42; 3.24) | 27.21 (215, 797, 1.10) | 24.61 (194, 756, 0.80) |
| `musl1336` | 2,404,818 | 83,796 | 16,859 (20.1%) | 16,077 | 2,492,660 | 1.01 (0.420, 1.87) | 3.77 (1.569, 5.20; 2.03) | 354.46 (142, 635, 0.30) | 353.11 (142, 634, 0.30) |

Source: `results/bench.log`. The digest column includes the masks. A batch's files are digested once and its spine runs once a unit, so `lua33` and `musl1336` have many events on few bytes.

- **The masks reduce the scalar work to a tenth of the lines.** An event is a `#` that is the first non-blank byte after a line start or after a `*/`, a newline that ends a line inside a block comment, or a spliced newline. On the large units 10.2% to 12.0% of lines have one.
- **The mask loop is throughput-bound**, 1.71 instructions a byte at 5.05 a cycle with no mispredicts (200 in `sqlite3`'s 10 MB). A build of the same loop without the comment reduction (`pext`/`pdep` of the `/*` and `*/` markers) read 0.196 cycles a byte on this host; its output was not kept.
- **The directive table is mispredict-bound**: `sqlite3`'s costs 6.12 M cycles beyond the masks, 290 cycles and 4.2 mispredicts a directive.
- **The spine's cost is its instructions** (415 to 1,016 an event) and it halves when the operand tokens of the 1,454 directives it reads (of 15,855 events on `sqlite3`) are kept with the file instead of made again.

The rule `cycles = 0.19 × instructions + 30..41 × mispredicts` holds for the digest (`sqlite3` 8.60 to 9.58 M against 9.57 measured; `radbin` 6.56 to 7.25 against 7.22; `lnk` 6.96 to 7.67 against 7.67) and underestimates `raddbg`'s (18.71 to 19.92 against 23.92) and the spine's (`sqlite3` 4.47 to 4.98 against 5.16, `raddbg` 7.65 to 8.47 against 11.00). The difference was not attributed; `raddbg`'s 32 MB of files and 22,680 macro names do not stay in L2.

### Against the two existing numbers

| M user cycles, warm | `sqlite3` | `raddbg` | `radbin` | `lnk` | `lua33` | `musl1336` |
|---|---:|---:|---:|---:|---:|---:|
| stock compile, all stages (their record) | 43.55 | 153.42 | 43.57 | 55.80 | 39.35 | 112.9 |
| #5265's serial directives-only pass (their record) | 12.21 | 31.32 | 13.39 | 14.05 | 55.67 | 469.85 |
| the engine's directive handlers today (#5490's record) | 3.578 | 10.317 | 4.462 | 4.484 | 6.865 | 17.562 |
| digest: no order | 9.57 | 23.92 | 7.22 | 7.67 | 2.81 | 3.77 |
| **spine: the ordered part** | **5.16** | **11.00** | **6.20** | **6.59** | 27.21 | 354.46 |
| spine over #5265's pass | 0.42 | 0.35 | 0.46 | 0.47 | 0.49 | 0.75 |

- On the single units the ordered part is 0.35 to 0.47 of #5265's pass, and still 1.07 to 1.47 times the engine's own directive handling.
- On batches the prototype's spine is not usable as it stands: it interprets every header again in every unit (2.49 M events for musl's 16,077 directive lines), where the engine replays headers. The transformer census below says how much of that a replay removes.

### Bottom-up, `sqlite3.c` (716,136 tokens after preprocessing)

| stage, owner | instructions a token | mispredicts a token | cycles a token | status |
|---|---:|---:|---:|---|
| digest: masks | 24.4 | 0.0003 | 4.82 | measured |
| digest: directive table, links, names | 19.2 | 0.124 | 8.54 | measured (digest less masks) |
| spine, tokenizing operands | 22.5 | 0.065 | 7.21 | measured |
| spine, tokens kept | 11.2 | 0.032 | 3.58 | measured |
| the engine's directive handlers that digest and spine replace | | | 5.00 | measured, #5490's record |
| whole stock compile | | | 60.8 | measured, their record |
| digest: masks, planned | | 0 | 2.8 | estimate: the loop without the comment reduction, 0.196 cycles a byte; the reduction moved to the lines that hold a marker |
| digest: directive table, planned | 4.4 | 0.044 | 2.3 | estimate: 150 instructions and 1.5 mispredicts a directive (keyword hash, name run and hash, one table row) |
| digest: floor | 7.4 | 0.030 | 2.1 to 2.4 | estimate: 25 instructions a block at 6 a cycle (0.065 cycles a byte); 60 instructions and one mispredict a directive, for its kind, at 25.6 to 35 cycles |
| spine: floor | 0.9 | 0.003 | 0.25 to 0.28 | estimate: 40 instructions an event and a mispredict every second conditional (2,350 of 4,646 are true) at 25.6 to 35 cycles |

The measured rows say what one thread would pay today: digest and spine are 20.6 cycles a token where the handlers they replace are 5.0. The planned digest with the spine that keeps its tokens would make them 8.7, still more than 5.0. **One thread loses with this split at every row**; it exists for workers, or for digests that are kept between compiles.

## Census

All from `results/*/census.txt`.

### What the spine does

| | `sqlite3` | `raddbg` | `radbin` | `lnk` | `lua33` | `musl1336` |
|---|---:|---:|---:|---:|---:|---:|
| units | 1 | 1 | 1 | 1 | 33 | 1,336 |
| files digested | 159 | 763 | 510 | 551 | 196 | 1,580 |
| directives interpreted (spine events) | 15,855 | 42,747 | 19,793 | 20,435 | 126,720 | 2,492,660 |
| conditionals evaluated | 4,646 | 6,474 | 4,290 | 4,499 | 28,645 | 455,414 |
| bytes entered | 11,199,688 | 38,807,389 | 11,273,217 | 12,267,437 | 33,074,194 | 134,031,599 |
| active text % | 56.8 | 76.8 | 51.6 | 54.9 | 27.0 | 13.4 |
| active directive % | 4.8 | 6.3 | 10.7 | 10.0 | 12.9 | 58.4 |
| skipped % | 38.4 | 16.9 | 37.7 | 35.2 | 60.1 | 28.3 |
| text runs | 6,878 | 13,655 | 9,339 | 9,627 | 48,772 | 584,416 |

A skipped group costs the spine one jump along the digest's conditional link, whatever its length.

### Reads, and replaying a header's subtree

A read is a conditional's or an include operand's look at macro state: whether a name is defined, a definition's value, that a name is not a macro, a file's `once` flag. An include instance replays when the same file was interpreted before under the same answers to everything its subtree read; its writes are then applied without interpreting it.

| | `sqlite3` | `raddbg` | `radbin` | `lnk` | `lua33` | `musl1336` |
|---|---:|---:|---:|---:|---:|---:|
| reads of macro state by directives | 6,763 | 10,308 | 7,248 | 7,658 | 58,169 | 861,764 |
| the fact was never written in the unit % | 53.3 | 49.0 | 40.0 | 40.7 | 39.1 | 76.9 |
| written by predefines or the command line % | 7.3 | 8.6 | 10.2 | 10.3 | 17.0 | 3.3 |
| written inside the unit % | 39.3 | 42.4 | 49.8 | 49.0 | 43.8 | 19.8 |
| include instances | 306 | 1,238 | 843 | 927 | 5,812 | 27,806 |
| within a unit: instances replayed % | 34.0 | 20.8 | 23.6 | 23.2 | 25.2 | 11.3 |
| within a unit: events replayed % | 5.5 | 14.7 | 8.8 | 9.9 | 9.7 | 0.9 |
| within a unit: facts checked a replay | 3.0 | 4.02 | 3.59 | 3.95 | 3.32 | 5.38 |
| across a batch's units: events replayed % | 5.5 | 14.7 | 8.8 | 9.9 | 75.7 | 67.4 |
| across units: facts checked a replay | 3.0 | 4.02 | 3.59 | 3.95 | 23.92 | 76.12 |
| across units: most facts in one replay | 19 | 31 | 31 | 31 | 251 | 268 |

Within a unit the replays are guarded re-includes, which the conditional link already makes cheap. Across a batch two thirds to three quarters of the events replay, for 24 to 76 fact checks each.

### Three ways to run the spine in parallel, none of which holds

**Chunks against a stale snapshot.** The main file's interpreted directives are cut into `K` chunks; a chunk runs against the macro table as it was `d` chunks earlier; it is wrong when any of its reads differs from the true one. Cells: chunks wrong / events in wrong chunks / events after a chunk's first wrong read (chunks made).

| | `sqlite3` | `raddbg` | `radbin` | `lnk` | `lua33` | `musl1336` |
|---|---:|---:|---:|---:|---:|---:|
| K=8, d=1 | 25.0% / 39.7% / 38.4% (8) | 50.0% / 100.0% / 99.8% (4) | 37.5% / 86.0% / 84.8% (8) | 0.0% / 0.0% / 0.0% (6) | 9.4% / 4.5% / 3.1% (96) | 19.4% / 15.4% / 15.1% (2385) |
| K=64, d=1 | 8.9% / 11.7% / 10.9% (56) | 50.0% / 99.7% / 93.6% (12) | 3.6% / 82.6% / 82.4% (55) | 0.0% / 0.0% / 0.0% (11) | 15.4% / 30.6% / 23.3% (240) | 31.5% / 39.5% / 36.8% (4028) |
| K=64, d=8 | 25.0% / 73.2% / 69.9% (56) | 75.0% / 100.0% / 98.7% (12) | 7.3% / 84.1% / 83.5% (55) | 9.1% / 0.0% / 0.0% (11) | 23.8% / 32.2% / 25.1% (240) | 42.3% / 47.6% / 46.7% (4028) |
| K=64, d=start | 73.2% / 90.2% / 81.6% (56) | 75.0% / 100.0% / 98.7% (12) | 25.5% / 97.7% / 96.6% (55) | 18.2% / 0.0% / 0.0% (11) | 26.2% / 32.8% / 25.8% (240) | 42.5% / 47.6% / 46.7% (4028) |
| K=512, d=1 | 1.9% / 15.9% / 15.2% (367) | 7.0% / 42.2% / 16.4% (57) | 2.9% / 82.6% / 82.3% (69) | 10.0% / 14.5% / 12.3% (20) | 17.7% / 79.5% / 73.3% (620) | 26.4% / 40.9% / 37.6% (5569) |
| K=512, d=8 | 6.0% / 19.6% / 17.7% (367) | 24.6% / 93.6% / 89.2% (57) | 5.8% / 84.1% / 83.5% (69) | 30.0% / 19.7% / 17.7% (20) | 29.4% / 89.1% / 84.3% (620) | 37.8% / 52.2% / 51.0% (5569) |

Few chunks are wrong and most events are in them: the wrong chunks are the ones that hold the big headers. The RAD units' main files have 11 to 69 directives that can be cut at, so their rows say little beyond that (`lnk`'s zeros are six to eleven chunks, not a result). With eight workers the snapshot is at least seven chunks old: `sqlite3` 73.2%.

**Rounds.** A conditional's round is one more than the round of its context and of every write it read; conditionals of one round could be evaluated together. The deepest round is 23 (`sqlite3`), 58 (`raddbg`), 46 (`radbin`), 58 (`lnk`), 22 (`lua33`) and 9 (`musl1336`), with tens to hundreds of 150-cycle events a round.

**The unit's final macro table.** See "lookup equals the unit's final state" below: 43.6% to 93.1%.

### What text needs from the store

| | `sqlite3` | `raddbg` | `radbin` | `lnk` | `lua33` | `musl1336` |
|---|---:|---:|---:|---:|---:|---:|
| macro names | 5,503 | 22,680 | 8,777 | 8,912 | 53,293 | 1,486,117 |
| with one version % | 99.1 | 98.9 | 97.9 | 97.8 | 97.6 | 99.6 |
| used in text % | 42.6 | 8.2 | 11.3 | 12.8 | 8.6 | 1.3 |
| identifiers in active text | 263,886 | 1,151,248 | 272,084 | 339,447 | 194,833 | 1,815,522 |
| on names never a macro in the unit % | 87.4 | 70.9 | 90.5 | 91.0 | 85.4 | 90.8 |
| macro uses | 32,818 | 331,729 | 23,985 | 28,498 | 25,863 | 154,224 |
| lookup equals the unit's final state, % of occurrences on macro names | 93.14 | 43.58 | 66.13 | 71.46 | 78.41 | 88.56 |
| uses whose expansion can reach `__COUNTER__` | 0 | 1 | 1 | 1 | 0 | 0 |
| uses whose expansion can reach `_Pragma` | 0 | 0 | 0 | 0 | 0 | 0 |
| `__COUNTER__` read by a conditional | 0 | 0 | 0 | 0 | 0 | 0 |
| **invocations not closed in their text run** | **0** | **0** | **0** | **0** | **0** | **0** |
| function-like names at a run's end | 0 | 0 | 0 | 0 | 0 | 0 |
| flattened templates | 2,420 | 2,187 | 1,285 | 1,405 | 4,680 | 20,376 |
| uses a template | 13.56 | 151.68 | 18.67 | 20.28 | 5.53 | 7.57 |
| templates rebuilt after a change, % of uses | 0.174 | 0.033 | 0.388 | 0.256 | 0.267 | 0.0 |
| names a use consults, mean | 2.28 | 1.65 | 4.71 | 4.46 | 4.37 | 2.76 |
| names a use consults, most | 25 | 784 | 784 | 784 | 88 | 40 |

- **Text runs are independent.** No function-like macro invocation runs past a directive in any workload, so each run can be lexed and expanded alone given the store as of its position.
- **The store must have versions.** Looking names up in the unit's final table is wrong for 7% (`sqlite3`) to 56% (`raddbg`) of the occurrences on macro names. With a clock a name it is exact, and 97.6% to 99.6% of names have one version.
- **A template** is a macro version's expansion flattened while nothing its expansion consults changes; 2,187 serve `raddbg`'s 331,729 uses and 0.033% of uses rebuild one.
- The counts are of top-level identifiers of active text: an identifier inside an argument is counted, a nested expansion's lookups are in "names a use consults".

### Digest from pieces, and digests ahead of the spine

| pieces | `sqlite3` | `raddbg` | `radbin` | `lnk` | `lua33` | `musl1336` |
|---|---:|---:|---:|---:|---:|---:|
| 64 KiB: pieces | 304 | 1,153 | 554 | 602 | 196 | 1,585 |
| start inside a comment % | 16.12 | 0.43 | 0.18 | 0.17 | 0.00 | 0.00 |
| bytes scanned under both states before they agree % | 0.6097 | 0.0073 | 0.0037 | 0.0033 | 0 | 0 |
| 4 KiB: pieces | 2,596 | 8,330 | 2,022 | 2,262 | 485 | 1,894 |
| start inside a comment % | 32.82 | 2.56 | 2.97 | 2.61 | 11.96 | 1.16 |
| bytes scanned under both states % | 6.6556 | 0.4477 | 0.4726 | 0.3856 | 1.1567 | 0.3726 |
| pieces whose two scans differ past the first line | 60 | 10 | 2 | 2 | 1 | 0 |

A piece's two scans agree from the first `*/` or the first line that ends outside a comment under both; until then both are kept. A third of `sqlite3.c`'s 4 KiB pieces start inside a comment.

| include closure: every literal `#include` from the inputs on, whatever the conditionals say | `sqlite3` | `raddbg` | `radbin` | `lnk` | `lua33` | `musl1336` |
|---|---:|---:|---:|---:|---:|---:|
| files | 420 | 840 | 569 | 615 | 242 | 1,579 |
| bytes | 15,113,013 | 39,430,139 | 14,197,785 | 15,111,920 | 1,687,700 | 2,391,158 |
| of which the units enter, files % | 37.6 | 89.0 | 89.5 | 89.4 | 80.6 | 100.0 |
| of which the units enter, bytes % | 67.5 | 81.1 | 49.7 | 52.6 | 89.1 | 100.0 |
| include lines that name no file found | 51 | 53 | 28 | 31 | 10 | 0 |
| operands that need the macro table | 1 | 2 | 0 | 0 | 1 | 0 |

Digesting the closure before the spine asks for a file reads 1.0 to 2.0 times the bytes a unit enters, and misses only the files behind the one or two computed operands.

## Eight ideal workers (warm cycles, the method of their `T0_8x`)

`all = S + (stock − E + D) / 8`, with the spine `S` serial, the stock compile less today's directive handlers `E`, and the digest `D` as added work shared out. #5265's row is their `P1 + (stock − P1) / 8` with `P1` their pass's user and kernel cycles.

| | stock | `E` | `D` | `S` | one thread: `stock − E + D + S` | #5265 `T0_8x` | **digest + spine** | file scope and object writer serial too (#5265 the same way) | `S` with tokens kept | `S = E` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | 43.55 | 3.58 | 9.57 | 5.16 | 54.71 (+25.6%) | 2.60 | **3.83** | 3.32 (2.35) | 4.97 | 4.46 |
| `raddbg` | 153.42 | 10.32 | 23.92 | 11.00 | 178.02 (+16.0%) | 3.28 | **4.81** | 3.21 (2.45) | 5.66 | 4.92 |
| `radbin` | 43.57 | 4.46 | 7.22 | 6.20 | 52.53 (+20.6%) | 2.53 | **3.63** | 2.92 (2.16) | 4.74 | 4.25 |
| `lnk` | 55.80 | 4.48 | 7.67 | 6.59 | 65.57 (+17.5%) | 2.88 | **4.00** | 3.19 (2.43) | 5.07 | 4.71 |

These are ceilings with ideal workers and free threads. On this host eight independent `sqlite3.c` compiles are 6.84 of 8 in cycles and the clock caps time near 7.1 of 8 (buster#5710), and a second thread costs kernel cycles of its own (#5265: 6.6 M on `sqlite3.c` for `--wf-pipe`'s). File scope and the object writer (their record: 2.03, 18.22, 3.36 and 4.06 M) are the next serial part, and on `raddbg` already the larger one.

## Reproduce

```sh
clang -O2 -g -march=znver5 -Wall -Wextra scripts/ppspine.c -o scripts/ppspine
CLANG=clang scripts/census.sh validate ROOT out
CLANG=clang scripts/census.sh census ROOT out
PIN="taskset -c 2" CLANG=clang scripts/census.sh bench ROOT out
```

`ROOT` holds `corpus/sqlite`, `corpus/libc/musl`, `corpus/musl-generated`, `lua/src`, `raddebugger/`, `lua33.list` and `musl1336.list` (the layout of `~/buster-fast-bench/5270-agy/inputs` on the 9700X; the corpora are not in this record). The RAD units need the X11, GL and freetype headers the 9700X has. `scripts/benchpress.sh STEP` is the wrapper each lock hold ran.

## Limits of this record

- The prototype's spine is a hash-table interpreter in portable C, not engine code: its instruction counts are an upper bound on what the design needs and not a measurement of the engine.
- Text is censused and not expanded: the independence of text runs is counted (invocations that cross a run's end, barriers) and not demonstrated by producing tokens in two orders.
- Timing is warm and in memory. A cold process adds opens, reads and page faults, which their record measured for #5265's pass (263 to 775 faults, 2.5 to 11.9 M kernel cycles) and which this split does not remove.
- No multi-thread run was made: every parallel figure is arithmetic on single-thread cycles.
- Diagnostics were not compared: validation is the macro table and the entered headers.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnu376PPTtj5o1UjU4N)
Model: Anthropic / claude-mythos-5-2
