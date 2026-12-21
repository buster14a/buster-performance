# Wavefront: bytes loaded and stored per source byte, a floor for each stage, and a design that moves less

Record for [buster14a/buster#5687](https://github.com/buster14a/buster/issues/5687) (part of
[#4961](https://github.com/buster14a/buster/issues/4961)). Measurement and design only: no engine change.

- **Compiler:** `buster14a/buster` `611c17495aafbdc0ec5219985fb8a48e609147db`, `buster-wf-cc` built with clang 23.1.8,
  `-O3 -g -march=znver5 -fno-strict-aliasing -static` (the build line is in `provenance.txt`).
- **Tracer:** a Pin tool (`tool/memtrace.cpp`, Pin from Intel SDE 9.58.0) that sees every user-mode load and store of one
  compile, run in a cloud container whose Xeon executes the `znver5` binary natively. Masked, compressed and gathered
  operands count their live elements only.
- **Hardware check:** the same binary and the same three units on the Ryzen 7 9700X (`benchpress`, CPU 2, under
  `exclusive.sh`, `perf stat -r 15`, five counters a group, never multiplexed): `9700x/`.
- **Units:** `sqlite3.c`, `shell.c` and musl's `vfprintf.c` with every input from the pinned corpus (the objects have the
  same SHA-256 in the container and on the 9700X); and, with the container's own headers, `sqlite3.c`, `shell.c`, Lua's
  `lvm.c` and `lapi.c`, c-testsuite `00150.c` and `raddbg_main.c`.

"Source byte" below is a byte of text that entered the compiler: the main file plus every header byte `read()` returned.
A load or store counts the bytes of its memory operand.

## Result

1. **`sqlite3.c` loads 19.4 bytes and stores 10.0 bytes per source byte** (186.3 MB and 95.9 MB for 9.61 MB of text, in
   18.3 M loads and 10.1 M stores, 96.1 M instructions). Smaller units move more per byte: `shell.c` 29.2 and 15.1,
   `vfprintf.c` 74.8 and 31.1; `raddbg_main.c` 30.2 and 16.5.
2. **Few of those bytes are new.** The compile reads 11.9 MB of distinct bytes (9.5 MB of them the source) and writes
   3.96 MB of distinct bytes, on 222,524 cache lines (14.2 MB, 1.48 bytes per source byte). Each stored byte position is
   written 24 times on average and each loaded one read 16 times.
3. **Over half of the traffic is state, not data.** 55.4 MB of the loads and 49.4 MB of the stores go through 19 KB of
   stack: 7.55 M loads and 6.53 M stores, which is 41% of all loads and 65% of all stores. 2.59 M of the stores are
   pushes and 0.47 M are return addresses (5.6 registers saved per call); the rest are spills. Engine scalars add 2.81 M
   loads and 1.07 M stores. `FUNC_BODY` alone has 4.54 M stack loads and 4.36 M stack stores for 521,045 body tokens.
4. **Floors for `sqlite3.c`:** the information floor (every input byte read once, every record byte written once) is
   3.1 bytes loaded and 1.6 stored per source byte. The practical floor on Zen 5 (full-register steps over text, one
   line per hash probe, full-register stores into sequential buffers, a return address per call, no saved registers,
   spills, reloaded constants or second passes over text) is **10.2 loaded and 5.7 stored**: 53% and 57% of today's
   bytes, 49% and 41% of today's loads and stores.
5. **Fills, not bytes, are what the caches see.** The modelled L1D takes 1.006 M line fills (6.7 bytes per source byte)
   and the 9700X counts 1.124 M; 0.45 M lines come from beyond L2 in the model. Each line enters L1 4.5 times and L2
   2.0 times. The source is 32% of L1 fills and 46% of L2 fills, because three stages read it.
6. **The kernel zeroes 2.4 times what `sqlite3.c` dirties** (11.0 MB against 4.5 MB of dirtied lines), 3.5 times for
   `shell.c`, 7.3 times for `vfprintf.c` and 12 times for a 413-byte test; nothing is copied for the main file or the
   object (both mapped), and headers cost one `read()` copy each (0.011 bytes per source byte on `sqlite3.c`).
7. **What this is worth.** On the 9700X `sqlite3.c` takes 41.1 M user cycles at 2.32 instructions per cycle and
   596,829 branch mispredicts (0.94 per expanded token), which at 25.6 to 35 cycles each are 15.3 M to 20.9 M cycles.
   The traffic between today and the practical floor is 15.2 M memory operations that hit L1; if each cost the average
   instruction (0.43 cycles) the bound is 6.6 M cycles (16%), and it is an upper bound, not a prediction. Earlier
   records already tested narrower token stores, a smaller mop ring, smaller sub-tiles, a source pack and per-arena
   page sizes and found them neutral or worse; this record agrees with them and does not propose them again.

## Whole compiles

`units/NAME/report.tsv` has the tables; `summary.tsv` this one. "L1 fill" and "L2 fill" are line fills of the modelled
caches times 64, per source byte. "Zeroed / dirtied" is the bytes the kernel handed over zeroed for this process's
anonymous mappings over 64 times the lines user code wrote.

| Unit | Text bytes | Instructions per byte | Loaded B/B | Stored B/B | Loads per byte | Stores per byte | L1 fill B/B | L2 fill B/B | Zeroed / dirtied |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3.c`, pinned headers | 9,609,792 | 10.0 | 19.38 | 9.98 | 1.90 | 1.05 | 6.70 | 3.01 | 2.44 |
| `shell.c`, pinned headers | 1,992,510 | 15.1 | 29.18 | 15.06 | 2.98 | 1.67 | 8.46 | 3.32 | 3.53 |
| musl `vfprintf.c` | 120,465 | 34.6 | 74.75 | 31.06 | 7.20 | 3.68 | 13.44 | 7.38 | 7.33 |
| `sqlite3.c`, container headers | 10,172,982 | 10.1 | 20.19 | 10.28 | 1.95 | 1.07 | 6.67 | 3.00 | 2.14 |
| `shell.c`, container headers | 2,598,070 | 14.6 | 29.43 | 14.91 | 3.52 | 2.26 | 7.53 | 3.04 | 3.23 |
| Lua `lvm.c` | 637,013 | 31.5 | 61.73 | 30.59 | 6.94 | 3.53 | 9.25 | 4.08 | 3.35 |
| Lua `lapi.c` | 399,213 | 18.3 | 42.14 | 19.10 | 3.93 | 2.07 | 7.03 | 3.50 | 5.66 |
| c-testsuite `00150.c` | 413 | 94.8 | 196.0 | 130.0 | 20.1 | 13.0 | 120.6 | 119.8 | 12.29 |
| `raddbg_main.c` | 32,247,755 | 15.3 | 30.22 | 16.54 | 3.32 | 1.91 | 10.05 | 4.30 | 1.27 |

The per-byte figures follow tokens, not bytes: `sqlite3.c` has 3.56 MB of skipped `#if` text and long comments, which
cost about two loads per 64 bytes and nothing afterwards.

## Check against the 9700X

Lean driver (no stage marks), same units, same objects. `9700x/results2.txt` and `results3.txt`; the first run
(`results.txt`) asked for six counters a group and counted nothing, because the NMI watchdog holds one of the six.

| | `sqlite3.c` | `shell.c` | `vfprintf.c` |
|---|---:|---:|---:|
| Instructions, tracer | 95,583,641 | 29,963,701 | 4,118,832 |
| Instructions, 9700X user | 95,447,876 | 29,963,554 | 3,981,655 |
| Loads, tracer | 18,225,070 | 5,896,724 | 852,194 |
| Stores, tracer | 10,026,010 | 3,298,991 | 435,034 |
| Load operations dispatched, 9700X | 28,544,289 | 8,667,838 | 1,132,409 |
| Store operations dispatched, 9700X | 15,683,012 | 4,854,766 | 598,499 |
| Operations dispatched / retired, 9700X | 1.616 | 1.498 | 1.373 |
| Loads dispatched / tracer loads | 1.566 | 1.470 | 1.329 |
| Stores dispatched / tracer stores | 1.564 | 1.472 | 1.376 |
| Store-to-load forwards, 9700X | 5,111,899 | 1,704,048 | 229,895 |
| L1D fills, 9700X (demand + hardware prefetch) | 1,123,608 (419,403 + 673,034) | 299,296 (120,462 + 171,340) | 32,285 (17,586 + 12,584) |
| L1D fills, model | 1,005,803 | 263,481 | 25,307 |
| of the 9700X's: from L2 / from L3 / from memory | 981,638 / 138,499 / 2,882 | 259,084 / 39,763 / 144 | 26,332 / 6,081 / 10 |
| Lines filled into L2, 9700X | 672,245 | 175,122 | 25,901 |
| Lines from beyond L2, model | 451,461 | 103,227 | 13,900 |
| User cycles | 41,130,525 | 12,053,985 | 1,734,909 |
| Branch mispredicts | 596,829 | 161,972 | 19,615 |
| Kernel cycles / instructions | 2,154,821 / 3,022,014 | 1,234,144 / 1,588,250 | 1,089,102 / 1,790,888 |
| Kernel L1D fills | 206,293 | 166,790 | 104,913 |
| Page faults | 291 | 139 | 179 |

- Instructions agree to 0.14% (`sqlite3.c`), 0.0005% (`shell.c`) and 3.4% (`vfprintf.c`, where start-up is a larger share
  and the two CPUs select different libc string routines).
- The dispatch counters include wrong-path operations. The 9700X dispatches 1.62 operations for each one it retires on
  `sqlite3.c` (54.6 M wrong-path operations for 596,829 mispredicts, 92 each), and loads and stores exceed the tracer's
  retired counts by the same factor to within 4%. So a mispredicting compile also *speculatively* loads and stores about
  half as much again as it retires.
- 5.11 M loads of `sqlite3.c` are forwarded from a store still in the store queue: that is the stack traffic of result 3
  seen by the hardware.
- The model has no prefetcher and the hardware's prefetchers fetch lines nobody asked for, so the model is 10% to 22%
  under the hardware on L1 fills and a third to a half under on lines entering L2. The runs repeat back to back, so the whole
  footprint stays in L3 and almost nothing comes from memory; a cold compile differs there.
- The kernel takes 5.0% of `sqlite3.c`'s cycles, 9.3% of `shell.c`'s and 38.6% of `vfprintf.c`'s on these warm repeats.
  [#5673](https://github.com/buster14a/buster/issues/5673) owns what the kernel side costs and how to lower it.

## Stage by stage: `sqlite3.c`

Stage-marked driver (`tool/wf_cc_trace.patch` turns the engine's own stage switch on; its objects are byte-identical to
the lean driver's and its totals are 0.5% above the lean trace's). 9,609,792 text bytes; the engine's census
(`buster-wf --census`) gives 3,563,469 skipped bytes, 633,396 expanded tokens (112,351 at file scope, 521,045 in
bodies), 25,407 macro stops producing 88,984 tokens, 10,398 directives, 2,544 functions and 295,624 mops; the lexer
emits 671,739 raw tokens (the count is the input's, from the `#5221` record).

| Stage | Instructions (M) | Loads (K) | Stores (K) | Loaded B/B | Stored B/B | L1 fills (K) | Lines from beyond L2 (K) |
|---|---:|---:|---:|---:|---:|---:|---:|
| READ | 0.01 | 1 | 0 | 0.00 | 0.00 | 0.2 | 0.2 |
| LEX | 15.54 | 2,474 | 1,153 | 4.96 | 2.13 | 240.2 | 180.9 |
| INTERN | 9.83 | 2,475 | 967 | 3.44 | 0.72 | 165.2 | 24.7 |
| PP | 6.88 | 1,535 | 794 | 2.49 | 1.23 | 239.5 | 93.3 |
| STRUCT | 2.44 | 316 | 162 | 0.24 | 0.24 | 58.0 | 35.8 |
| FILE_SCOPE | 4.34 | 877 | 525 | 0.58 | 0.36 | 34.7 | 16.2 |
| FUNC_BODY | 50.51 | 9,141 | 5,999 | 5.28 | 4.21 | 152.6 | 47.0 |
| ENCODE | 5.83 | 1,285 | 427 | 2.23 | 1.01 | 85.2 | 26.5 |
| ELF_WRITE | 0.61 | 161 | 75 | 0.15 | 0.08 | 28.4 | 25.3 |
| before the first stage | 0.09 | 19 | 8 | 0.02 | 0.01 | 1.7 | 1.5 |
| **Total** | **96.08** | **18,283** | **10,111** | **19.38** | **9.98** | **1,005.8** | **451.5** |

### Where the bytes go

Top buffers of `units/h_sqlite3/report.tsv`, megabytes over the compile. "Distinct" is distinct byte positions.

| Buffer | Loaded | Stored | Distinct read | Distinct written | Loads (K) | Stores (K) | L1 fills (K) | From beyond L2 (K) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| stack | 55.39 | 49.44 | 0.019 | 0.018 | 7,554 | 6,532 | 16.9 | 1.5 |
| source text (main file) | 34.18 | 0 | 9.507 | 0 | 1,153 | 0 | 317.3 | 209.6 |
| constants in the image | 32.21 | 0 | 0.027 | 0 | 2,100 | 0 | 24.8 | 2.7 |
| engine scalars (fields under 2 KiB) | 14.98 | 5.36 | 0.003 | 0.005 | 2,812 | 1,068 | 8.4 | 0.7 |
| identifier tables (`t1s_sets`, `t1_sets`) | 20.55 | 0.35 | 0.550 | 0.311 | 587 | 22 | 50.3 | 23.4 |
| raw token offsets (`buf1_data`) | 6.36 | 8.23 | 0.134 | 0.134 | 383 | 393 | 103.9 | 9.7 |
| expanded token data (`data_buf0`) | 1.55 | 6.06 | 0.234 | 0.234 | 273 | 129 | 93.7 | 49.8 |
| raw token kinds (`buf1_kind`) | 2.73 | 3.76 | 0.033 | 0.034 | 68 | 312 | 26.0 | 2.7 |
| mop ring | 2.73 | 3.06 | 0.064 | 0.064 | 83 | 355 | 73.0 | 10.7 |
| raw token lengths (`tok_len_buf0`) | 0.99 | 3.61 | 0.045 | 0.045 | 281 | 117 | 19.0 | 3.9 |
| expanded token kinds (`kind_buf0`) | 2.62 | 1.62 | 0.059 | 0.059 | 1,032 | 78 | 44.7 | 10.4 |
| object text | 0 | 2.87 | 0 | 1.426 | 0 | 117 | 43.8 | 30.3 |
| encoder patch records (`patches`) | 0.22 | 2.33 | 0.024 | 0.024 | 56 | 37 | 7.1 | 3.3 |
| depth columns (`paren_depth`, `brace_depth`) | 0.16 | 1.30 | 0.071 | 0.116 | 57 | 20 | 34.1 | 20.3 |
| identifier index lists (`intern_*_idxs`) | 0.67 | 2.07 | 0.003 | 0.003 | 332 | 31 | 5.1 | 0.3 |

By stage, the large entries (`units/h_sqlite3/stagebuf.tsv` has all of them):

- **LEX** loads the main file's text 22.77 MB for 9.51 MB (587 K loads): `wf_lex_tile_core` 14.50 MB over about
  6.05 MB of active text (2.4 times), `wf_warp_inactive_if` 7.02 MB over the 3.56 MB of skipped text (2.0 times). It
  loads 13.73 MB of constants in 396 K loads, moves 7.48 MB and 5.57 MB through the stack, and stores 13.67 MB of raw
  token columns for 4.03 MB of live token bytes (the 3.4 times of the `#5221` record, which found the full-width
  stores free).
- **INTERN** loads 20.08 MB of identifier-table lines (569 K probes), re-reads 3.57 MB of identifier text (2.39 MB
  distinct, 46 K L1 fills, because the text left L1 after LEX), and rewrites 1.40 MB of token data in place.
- **PP** loads 6.98 MB of source text only to count newlines for `__LINE__`
  (`wf_pp_count_newlines_avx512`, 109 K loads of 64 bytes, 110.9 K L1 fills, 52.7 K lines from beyond L2: the largest
  single avoidable source of both; the [`#5489` record](../wavefront-5489-pp-bucket-d-census-2026-12-18/README.md)
  priced it at 0.23 M cycles). It reads the raw columns once (6.94 MB) and stores 7.08 MB of expanded columns for
  3.17 MB of live token bytes.
- **STRUCT** is the cheapest stage per token: 0.5 loads and 0.26 stores a token. It stores 1.30 MB of depth bytes, of
  which later stages read 0.16 MB.
- **FILE_SCOPE** moves 2.72 MB and 2.53 MB through the stack out of 5.55 MB and 3.45 MB.
- **FUNC_BODY** moves 31.26 MB and 30.67 MB through the stack and 10.21 MB and 4.92 MB through engine scalars, out of
  50.75 MB and 40.49 MB. Its data are 3.06 MB of mop stores, 1.84 MB of token loads and 1.28 MB of binding
  loads. Per body token: 17.1 stack operations, 5.5 scalar operations, 0.67 calls, 3.65 pushes.
- **ENCODE** loads 11.89 MB of encoding tables (543 K loads, about 9 full registers and two 16-element gathers a
  flush), reads the mops once, stages 4.17 MB of whole registers on the stack, and stores 2.48 MB of text for
  1.11 MB and 2.33 MB of patch records of which 0.22 MB is read
  ([#5240](https://github.com/buster14a/buster/issues/5240) has the dead side records).

### Calls and saved registers

`units/NAME/kinds` and `rtnkinds`. `sqlite3.c` makes 466,437 calls and executes 2,591,001 pushes and 2,514,950 pops.
The routines that push most: `wf_eval_expr` 445,518 (56,106 entries, 7.9 each), `wf_eval_direct_call_hot` 94,394,
`wf_expr_unary_io_cold` 91,188, `wf_load_widen_warm` 71,826, `wf_expr_lparen_type_io_cold` 68,768,
`wf_expr_postfix_slow_io_cold` 66,725, `wf_parse_fast_type_warm` 58,968, `wf_stmt_local_decl_impl_warm` 56,546,
`wf_intern_t1s_miss_ctx` 55,566 (14 an entry), `wf_handle_directive` 51,532 (13 an entry),
`wf_lower_function_body_fast` 51,484. `wf_eval_expr` holds 17% of the pushes and no other routine more than 4%: the
saves are spread over the call tree. `wf_eval_expr` itself has 1.74 M stack loads and 1.65 M stack stores, of which 0.45 M each are its pushes
and pops and the rest spills inside the loop, the ones [#5217](https://github.com/buster14a/buster/issues/5217) lists
from the disassembly.

## Floors

Two floors, per stage, for `sqlite3.c` (`units/h_sqlite3/floors.tsv`, computed by `tool/floors.pl` from the tables and
the census; both are derived, not measured).

**Information floor.** Only the payload moves, once: LEX loads each text byte and stores 6 bytes a raw token; INTERN
loads each identifier's text, 4 bytes of token data and 8 bytes of table entry, and stores the 4-byte identifier and
the new table bytes; PP loads the raw tokens and the macro bodies it expands and stores 5 bytes an expanded token;
STRUCT loads the kinds and stores two depth bytes and six mask bits a token; FILE_SCOPE and FUNC_BODY load 7 bytes a
token and the distinct table bytes they read, and store the distinct table bytes they write and 8 bytes a mop; ENCODE
loads the mops and stores the text, patches and relocations once; ELF_WRITE loads and stores its distinct bytes.

**Practical floor on Zen 5.** Today's traffic, minus what is state rather than data, keeping every form the 9700X
records found to pay:

- kept as measured: full-register stores into the token columns, mop ring and text; one table line per probe; the
  encoder's tables and its staging on the stack; data-indexed lookups;
- text in LEX: each skipped byte loaded once and each active byte twice (the block and its one-byte-shifted twin);
  text in PP: no newline recount;
- stack: one 8-byte store and load per call (the return address) at today's call counts, and nothing else: no saved
  registers, no spills;
- engine scalars: their stores stay (the state does change) and each is read back once;
- constants in the three text stages: none reloaded (this also removes some data-indexed table loads, so the floor is
  slightly low there).

Bytes per source byte:

| Stage | Loaded today | Stored today | Practical loaded | Practical stored | Information loaded | Information stored |
|---|---:|---:|---:|---:|---:|---:|
| READ | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| LEX | 4.96 | 2.13 | 1.76 | 1.59 | 1.00 | 0.42 |
| INTERN | 3.44 | 0.72 | 2.98 | 0.53 | 0.68 | 0.18 |
| PP | 2.49 | 1.22 | 1.00 | 0.84 | 0.47 | 0.33 |
| STRUCT | 0.24 | 0.24 | 0.19 | 0.20 | 0.07 | 0.18 |
| FILE_SCOPE | 0.58 | 0.36 | 0.23 | 0.11 | 0.09 | 0.03 |
| FUNC_BODY | 5.28 | 4.21 | 1.77 | 1.31 | 0.41 | 0.27 |
| ENCODE | 2.23 | 1.01 | 2.20 | 1.01 | 0.36 | 0.15 |
| ELF_WRITE | 0.15 | 0.08 | 0.09 | 0.07 | 0.04 | 0.04 |
| **Total** | **19.36** | **9.97** | **10.22** | **5.65** | **3.12** | **1.61** |

Operations, and the control traffic the practical floor removes:

| Stage | Loads | Stores | Stack loads | Stack stores | Calls | Pushes | Scalar loads | Scalar stores | Constant loads | Practical loads | Practical stores |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| LEX | 2,474,210 | 1,153,380 | 968,349 | 737,970 | 46,907 | 271,390 | 286,571 | 28,929 | 429,680 | 735,670 | 462,317 |
| INTERN | 2,474,720 | 967,228 | 398,410 | 247,572 | 11,343 | 112,206 | 161,406 | 23,766 | 43,783 | 1,906,230 | 730,999 |
| PP | 1,534,621 | 793,699 | 744,357 | 551,573 | 26,865 | 179,769 | 178,880 | 11,668 | 94,697 | 446,118 | 268,991 |
| STRUCT | 316,191 | 162,194 | 66,294 | 56,251 | 7,374 | 8,272 | 21,585 | 67 | 0 | 235,753 | 113,317 |
| FILE_SCOPE | 876,677 | 524,757 | 442,510 | 399,596 | 17,838 | 108,391 | 174,935 | 37,470 | 0 | 314,540 | 142,999 |
| FUNC_BODY | 9,141,151 | 5,999,179 | 4,540,418 | 4,363,294 | 347,222 | 1,903,037 | 1,925,492 | 964,728 | 0 | 3,987,191 | 1,983,107 |
| ENCODE | 1,285,376 | 426,860 | 319,599 | 147,712 | 4,578 | 4,161 | 35,110 | 400 | 0 | 1,250,666 | 426,860 |
| ELF_WRITE | 160,593 | 75,193 | 74,338 | 21,704 | 2,834 | 43 | 22,082 | 6 | 0 | 67,013 | 56,323 |
| **Total** | **18,264,498** | **10,102,791** | **7,554,892** | **6,525,838** | **464,996** | **2,587,354** | **2,806,210** | **1,067,100** | **568,160** | **8,943,475** | **4,185,083** |

The same rules without a census (so without the lexer's text rule) put the practical floor at 50% and 52% of today's
bytes for `shell.c`, 38% and 46% for `vfprintf.c` and `lvm.c`, and 58% and 60% for `raddbg_main.c`
(`units/NAME/floors.tsv`).

Reading the two floors per stage:

- **INTERN, STRUCT, ENCODE and ELF_WRITE are at their practical floors** (87%, 80%, 99% and about 65% of today's
  bytes; ELF_WRITE is 1% of the traffic). INTERN's distance from its information floor is the 64-byte table line per
  probe, STRUCT's is nothing, ENCODE's is its tables and its over-stores of text.
- **LEX is at 2.8 times its practical floor in loads**: constants (0.29 of today's bytes), stack (0.16), text read
  more than twice (0.17). Its stores are at 1.3 times.
- **PP is at 2.5 times**: stack (0.21 of its loaded bytes), the newline recount (0.29), constants (0.06).
- **FUNC_BODY is at 3.0 times in loads and 3.2 times in stores**, all of it stack and scalars. Its information floor
  is 13 times lower in loads and 15 times lower in stores than today.
- **FILE_SCOPE is at 2.6 and 3.2 times**, the same cause at a tenth of the volume.

Floors for fills and for the kernel:

- **L1 fills.** A line must enter L1 once: 222,524 fills (1.48 bytes per source byte) if nothing came back. Today
  1,005,803. The causes, largest first: the source enters three times (LEX 149.6 K, PP's newline count 110.9 K,
  INTERN's identifier text 46.0 K; floor 148.6 K); the raw token columns enter once per stage that walks them
  (`buf1_data` LEX 34.2 K, INTERN 35.2 K, PP 34.3 K) and the expanded ones once per later stage (`data_buf0` PP 41.3 K,
  FUNC_BODY 34.1 K, FILE_SCOPE 10.6 K), because one batch of them is larger than L1; every mop line enters twice
  (FUNC_BODY 36.9 K, ENCODE 36.1 K), because the 64 KiB ring is larger than the 48 KiB L1D. The second and third are
  deliberate L2-resident buffers: the `#5241` record found a smaller ring neutral to 1% worse, and earlier sub-tile
  sweeps cut L1 misses in one record and doubled L2 misses in another.
- **Lines from beyond L2.** Floor 222,524, today 451,461 in the model. The source comes twice (LEX 148.6 K, PP's
  newline count 52.7 K); the expanded-token columns of the tile come back each time the tile is refilled
  (`data_buf0` 49.8 K, the depth columns 20.3 K, kinds 10.4 K), because one lap of the tile, with the text it lexes,
  touches more than the 1 MiB L2; the mop ring 10.7 K.
- **Kernel.** The floor of zeroing is the dirtied bytes, 4.52 MB for `sqlite3.c`; today 11.0 MB, almost all in five
  huge pages. The floor of copying is zero and today's is 0.10 MB of header `read()`s. Zeroed bytes are a poor guide
  to cost, though: the ceiling review prices a huge page at 0.11 M cycles and a first-touched 4 KiB page at about
  1,900, so a huge page is cheaper than the 58 small pages it replaces even when most of it stays clean. The
  [`#5267` and `#5283` record](../wavefront-5267-5283-arena-census-2026-12-17/README.md) and the
  [`#5279` record](../wavefront-5279-c1-cold-kernel-arena-2026-12-18/README.md) already measured page-size choices
  per arena.

## What moving costs: the bottom-up terms

Measured on the 9700X today (rows marked M), `sqlite3.c`, 633,396 expanded tokens, 9,609,792 text bytes:

| Term | Value | |
|---|---:|---|
| Instructions per token | 150.7 | M |
| User cycles per token | 64.9 | M |
| Instructions per cycle | 2.32 | M |
| Branch mispredicts per token | 0.942 | M |
| Mispredict cycles per token at 25.6 to 35 cycles | 24.1 to 33.0 (37% to 51% of user cycles) | derived |
| Loads and stores per token (retired) | 28.8 and 15.8 | tracer |
| of them stack and engine scalars | 16.4 and 12.0 | tracer |
| Store-to-load forwards per token | 8.1 | M |
| L1D fills per token (demand / with prefetch) | 0.66 / 1.77 | M |
| L1D fills from L3 or memory per token | 0.22 | M |
| Kernel cycles per token, warm repeat | 3.4 | M |
| User cycles per text byte | 4.28 | M |

Three ways data movement costs cycles here, each with its bound:

1. **Operations that hit L1** (all the stack and scalar traffic, the constants, the re-read text, the over-stores).
   They cost issue slots and little else: forwarded stack loads are short, and the engine is not issue-bound at 2.32
   instructions per cycle. Removing all 15.2 M operations between today and the practical floor at the average 0.43
   cycles per instruction bounds the gain at 6.6 M cycles (16% of user cycles). The `#5298` plan reports FUNC_BODY's
   back-end stall time at 0.7 M cycles against about 10 M for its mispredicts, which says the real figure is well
   under the bound unless the removed loads feed mispredicted branches.
2. **Fills.** 419 K demand L1 fills; at about 10 extra cycles for a line from L2 and 45 for one from L3, with none
   overlapped, the bound is 4 M to 9 M cycles; sequential streams (source, columns, text) are prefetched, so most of
   it is not paid. The ceiling review's stage counters have the measured share.
3. **Kernel.** 2.15 M cycles for `sqlite3.c`, 1.09 M for `vfprintf.c` (38.6% of that compile).

So the whole of data movement is bounded at 30% to 40% of `sqlite3.c`'s cycles, and the part the practical floor
removes (the first term and the source's second trip) at about 7 M cycles; the mispredict term is larger than either.

## A design that moves less

Ordered by traffic removed. Each item has what moves today, what would move, and the check that would confirm or
refute it on the 9700X. None is built.

### 1. State in registers, not on the stack (the 57% of loads and 75% of stores that are state)

Today a stage is a tree of calls that hands a pointer to the engine around: cursors, output positions and limits live
in `WfEngine` fields or in the caller's frame, every out-of-line call saves and restores 5.6 registers on average,
and what is live across the call is spilled. The floor is one return address per call.

- **One frame per stage loop.** The loop that walks a tile owns its cursor, limit, output pointers and the two or
  three values every token consults, in registers, for the whole tile; `WfEngine` fields are written at tile and
  function boundaries only. Helpers that run more than once per few tokens take those values as arguments and return
  the advanced cursor in registers instead of reading and writing `eng->...` (today 2.81 M loads against 1.07 M
  stores: each scalar is read 2.6 times per write).
- **Save sets sized to the call's frequency, both ways.** Cold helpers already use `preserve_most` so that the hot
  loop spills nothing around them (11 to 16 pushes an entry, 0.64 M pushes in all). The warm middle is where
  the volume is: `wf_eval_expr`'s helpers and the statement lowerers run tens of thousands of times with 6 to 8
  pushes each. For those, a convention with no callee-saved registers (clang's `preserve_none`) and arguments in
  registers removes the pushes, at the price of the caller keeping fewer values live across the call; whether that
  nets out is exactly what the tracer's `kinds` table measures per stage.
- **`wf_eval_expr`'s own spills** (1.2 M stores and 1.3 M loads besides its pushes): #5217's first item, now sized.
- **Limits already measured:** the hot back end must stay under 10.5 KB of text (`#5098`, #5217), so this cannot be
  done by inlining the helpers; a loop-carried token index must not sit on a data-dependent chain (#5104).
- **Check:** FUNC_BODY stack operations per body token from 17.1 to under 6 and scalar loads per token from 3.7 to
  under 2 in this tracer, with FUNC_BODY cycles and instructions at three placements and the hot text size as gates.
  The bound for all stages is 6.6 M cycles on `sqlite3.c`; a FUNC_BODY-only change that gains under 0.5 M refutes it.

### 2. One pass over the text

The text is loaded 3.6 times in bytes and enters L1 three times.

- **Newline counts from the lexer.** LEX and the skipped-group scanner already hold a newline mask for every block
  they load. One 32-bit running count per emission (0.23 MB a compile, written with the token columns) gives
  `__LINE__` from one entry and one block, and removes 6.98 MB of loads, 110.9 K L1 fills and 52.7 K lines from
  beyond L2 (11% and 12% of the model's totals). The `#5489` record lists a `__LINE__` checkpoint for the same cost
  and prices the rescans at 0.23 M cycles on `sqlite3.c`.
- **Identifier hashing where the bytes are.** INTERN re-reads 3.57 MB of identifier text that LEX had in a register a
  batch earlier (46 K L1 fills). Hashing in LEX would need the hash in the token record, and the `#5221` record shows
  the 4-byte data field is fully used as an offset by later consumers, so this is a larger change than its 1.9% of
  loaded bytes justifies. Not proposed.
- **The lexer's second load of each block** (2.4 loads of text per active byte, 2.0 per skipped byte) is an L1 hit
  that replaces a cross-lane shift; the practical floor keeps it.
- **Check:** PP's L1D and L2 misses in `--perf-stages` and its cycles; the gain must reach the 0.23 M the record found.

### 3. Intermediate records: keep the formats

Raw tokens (6 bytes), expanded tokens (5 bytes) and mops (8 bytes) are stored 3.4, 2.2 and 1.3 times their live
bytes, and the object text 2.0 times, all by full-register stores into sequential buffers that stay in L1 or L2.
The `#5221` record measured guarded, narrower and masked stores on the 9700X and found no gain; the `#5241` record did
the same for a smaller mop ring. This record's op counts agree: the raw and expanded token columns take 1.03 M of the 10.1 M stores.
No change proposed.

What the trace adds is which columns are stored and seldom read: the expanded `data` column (6.06 MB stored, 1.55 MB
loaded: consumers need a punctuator's kind, not its data), raw token lengths (3.61 MB stored, 0.99 MB loaded), the
encoder's patch records (2.33 MB stored, 0.22 MB loaded, #5240) and the depth columns below. Storing fewer of these
bytes needs a per-token branch or a compress, which is what `#5221` found not to pay.

### 4. Temporary columns: the depth columns

STRUCT stores a paren depth and a brace depth byte for every token (1.30 MB, 20,312 full-register stores), and later
stages read 0.16 MB of them in 57 K point lookups. The lines are new at each tile refill, so the stores bring 34.1 K
lines into L1 and 20.3 K from beyond L2 (4.5% of the model's total), the highest ratio of far fills to bytes read of
any column.

A depth per 64-token word (2 bytes each, 40 KB a compile instead of 1.30 MB) and a popcount of the open and close
masks inside the word at each lookup gives the same answer. It trades 20 K stores and their fills for two more loads
at each of 57 K lookups, so the bytes moved are about equal (1.46 MB today, about 1.4 MB after) and only the fills and
STRUCT's two prefix scans are saved. There are 153 uses of the two columns in the engine, so it is not small.
**Check before building:** STRUCT's L2 misses and cycles from `--perf-stages` against the ceiling review's (51.2 K L1D
misses for the stage); under 0.2 M cycles for the stage's far fills refutes it.

### 5. Arena initialization

| Unit | Zeroed by the kernel | in huge pages | Dirtied by user code | Zeroed / dirtied | Copied by `read()` |
|---|---:|---:|---:|---:|---:|
| `sqlite3.c` | 11.01 MB | 10.49 MB | 4.52 MB | 2.44 | 0.10 MB |
| `shell.c` | 8.84 MB | 8.39 MB | 2.50 MB | 3.53 | 0.12 MB |
| `vfprintf.c` | 5.07 MB | 4.19 MB | 0.69 MB | 7.33 | 0.12 MB |
| `lvm.c` | 5.48 MB | 4.19 MB | 1.63 MB | 3.35 | 0.64 MB |
| `raddbg_main.c` | 35.40 MB | 33.55 MB | 27.93 MB | 1.27 | 5.31 MB |
| `00150.c` | 0.37 MB | 0 | 0.03 MB | 12.29 | 413 B |

User code dirties 4.52 MB of lines for 3.96 MB of distinct written bytes on `sqlite3.c`, so whatever it initializes
itself is inside that; the excess is the kernel's page granularity. For `vfprintf.c` the
two huge pages hold the tile with the header tables, and the identifier and macro tables; 0.88 MB more arrives as 214
small pages (the static engine, the stack, small arenas). The design that zeroes least (small pages everywhere) is
the one that costs most, per the prices above, and the records named in "Floors" tested the per-arena choices. What
the byte view adds for [#5673](https://github.com/buster14a/buster/issues/5673): a small unit dirties 0.69 MB spread
over two huge pages and 214 small ones, and would fit one huge page.

### 6. Cache-line amplification

- **Writes are dense.** 64 bytes times the lines written over the distinct bytes written is 1.14 for the compile.
  The sparse ones are the hash tables (`t1s_sets` 2.4, `t1_sets` 1.7, `member_l1` 2.1, the header and identifier
  slab 3.3), which is what hashing costs, and ELF_WRITE (2.1).
- **Pages are dense too**, except tables reached by hash: `members` touches 128 pages for 1,349 lines.
- **Refetching is the amplification that matters:** 4.5 L1 fills and 2.0 far fills per distinct line, with the causes
  and the already-measured limits in "Floors". Items 2 and 4 are the two this record adds.

### What the redesign would move

| | Loaded B/B | Stored B/B | Loads (M) | Stores (M) | L1 fills (K) | Lines from beyond L2 (K) |
|---|---:|---:|---:|---:|---:|---:|
| Today | 19.36 | 9.97 | 18.26 | 10.10 | 1,006 | 451 |
| 1. State in registers (floor) | 13.52 | 5.65 | 9.75 | 4.19 | 1,006 | 451 |
| 2. One newline pass | 12.80 | 5.67 | 9.64 | 4.24 | 895 | 399 |
| 4. Depth per word | 12.92 | 5.54 | 9.75 | 4.22 | 862 | 379 |
| Lexer constants and text at the floor | 10.35 | 5.54 | 9.05 | 4.22 | 862 | 379 |
| Information floor | 3.12 | 1.61 | | | 223 | 223 |

The rows are cumulative and derived from the tables above; item 1's row is its floor, not an estimate of what a first
change reaches.

## What this record does not show

- Cycles per item: only the bounds above. Every item needs its own 9700X measurement before it is built.
- Cold compiles: the trace is of one process whose inputs are in the page cache, and the 9700X runs repeat.
- The kernel's own loads and stores (the hardware table has its counters), and wrong-path traffic (the tracer sees
  retired instructions; the hardware table has the factor).
- Batches and unity builds: single units only.
- The stage-marked driver adds a 24-byte `read()` at each of 3,146 stage switches; those reads are excluded from the
  kernel's figures and the user-side traffic of the switch is in the totals (0.5%).

## Files

The tracer's maintained version is in buster: `tools/wavefront/wf_memtrace.c` builds the stage-marked driver and the
Pin tool, runs the trace and prints `report.tsv`'s tables
([buster#5716](https://github.com/buster14a/buster/pull/5716), its guide's "Data movement by stage and buffer"). `tool/`
below is the version that made this record's numbers; the new harness reproduces `units/h_sqlite3` to 13 loads in
18.28 M with the same stores.

- `tool/memtrace.cpp`, `tool/makefile`: the Pin tool (`make PIN_ROOT=.../pinkit obj-intel64/memtrace.so`). Per
  (cache line, stage) it keeps bytes loaded and stored, read and write byte masks, operation counts and the fills of a
  modelled Zen 5 hierarchy (L1D 48 KiB 12-way, L2 1 MiB 16-way, L3 32 MiB 16-way, LRU, each level seeing the misses of
  the one above); per stage and routine, operations by address class; per stage and routine, calls, returns, pushes
  and pops; first-touched pages; system calls.
- `tool/analyze.c`: names each line's buffer from the engine's and tile's layouts (`tool/engine_layout_*.txt`,
  `tool/tile_layout.txt`, from gdb's `ptype /o`), the engine's pointers read at exit (`tool/slots_*.txt`, made by
  `tool/mkslots.sh`) and the symbol table, and prints `report.tsv`.
- `tool/floors.pl`, `tool/summary.sh`: the floors and `summary.tsv`.
- `tool/hermetic.sh`, `tool/corpora.sh`, `tool/units.sh`, `tool/wf_cc_trace.patch`: the runs.
- `units/NAME/`: `report.tsv` (by stage, by buffer, stage by buffer, kernel, first-touch pages), `stagebuf.tsv` (every
  stage and buffer), `floors.tsv`, and the tool's raw `stages`, `kinds`, `rtns`, `rtnkinds`, `sys`, `slots`, `pages`,
  `maps`, `smaps`. `h_` marks the pinned-header units. The per-line tables (`*.lines`, 28 MB for `sqlite3.c`) and
  `raddbg`'s system-call log (1.1 MB) are not kept; the runs remake them.
- `lean/`: stage totals of the lean driver's traces of the three pinned units.
- `9700x/`: scripts, logs and results of the three locked runs, with the busy-process lines before and after.
- `provenance.txt`, `SHA256SUMS`.
