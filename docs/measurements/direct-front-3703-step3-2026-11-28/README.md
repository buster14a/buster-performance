# The direct path's front as two passes on one lane (buster#3703, step 3): what was built and measured

[buster#3703](https://github.com/buster14a/buster/issues/3703)'s step 3 asked for the front of `c_direct` as two
passes on one lane, in the compiler, with today's token stream: pass A (the scan: two words a block of 64 bytes and
the list of the `#` that start directive lines), pass B (the text between two directive lines as windows of raw
tokens from those words, numbers, names whose table slot holds what an occurrence emits, bulk copies to the stream),
today's directive and expansion code as the events' handlers, and a skipped group as a jump along pass A's list. Its
gate: the front's stage on `sqlite3.c` no slower than today's; refuted if slower by 2% once tuned; small units
(musl's, Lua's) not slower. This record is what the change was measured and checked with. The design is buster's
[`docs/direct-path-redesign.md`](https://github.com/buster14a/buster/blob/main/docs/direct-path-redesign.md), the
prototype it ports is [the redesign's record](../direct-redesign-2850-2026-11-28), and the change is
[buster#3715](https://github.com/buster14a/buster/pull/3715).

**The gate is refuted.** The front's stage is 7.27 ms and 36.74 M user cycles where today's is 6.51 ms and 32.55 M:
13% slower, with the same object. Small units are slower too: musl's 1,355 units take 21% more user cycles (14% more
time), Lua's 19% (14%), a one-function unit 10% (5%). The stream is today's on every unit of the corpus, and where
random texts part the two fronts today's is the one that misreads.

- **Host:** `benchpress` (Ryzen 7 9700X), every run under `~/buster-fast-bench/exclusive.sh` by itself, a run a
  hold, pinned to CPU 2 (`scripts/lock.sh`). The lock's lines that name other sessions are removed from the files.
  The host was shared with several sessions all day, with fifty waiters on the lock and builds of minutes in it by
  the evening: the base was run again beside each build, and the last readings (`results/f8-*`, `scripts/par.sh`)
  are each a waiter of its own, all at once, so that each is still one short hold.
- **Unit:** the frozen `sqlite3.c` (9,507,037 bytes) with the corpus's headers and predefines and the 9700X job's
  options (`-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE`).
- **buster:** main `a65eb90` (`base`, the base of the builds up to `hf`) and main `5fec6ce` (`base7`, the base the
  change is on; main's front is the same source in both), and the change's tree at each of its states, shipped as a
  diff (`scripts/push-tree.sh`) and applied to a clone of the base on the host. `hf9` is the change as its pull
  request has it (buster `cc4118a`): `hf8` with the parity of a block's quotes by a deposit and a subtraction (BMI2)
  where `hf8` has a carry-less multiply, which CI's `vector` target does not build (the host's feature set has no
  PCLMUL; the pull request's first CI run stopped there), and with a test case and a test helper's allocation size.
- **Builds:** on the host with the 9700X job's clang 23.1.4, `-march=znver5 -O3`, static: the harness of
  [the redesign's record](../direct-redesign-2850-2026-11-28) (`scripts/direct_main.c`, `scripts/mk.sh`) around each
  tree's `c_direct.c` with the product's flags. Its object for the unit is the product's (2,056,632 bytes, sha256
  `61550269372a26d9f6024e82f8c4528943759a3aec4f02bb19985f129f60280b`) for every build below.
- **Counters** are user mode's, at each stage's mark; 31 compiles in a process, medians (`scripts/stage.sh`).

## The front's stage

`results/*-{base,NAME}-TURN.out`, `results/f8-stage-NAME-TURN.out` (`hf8`, `base7`) and
`results/f12-stage-NAME-TURN.out` (`hf9`, `base7`). The builds, in the order they were made:

| build | what it adds | ms | user cycles | instructions | mispredicted |
| --- | --- | ---: | ---: | ---: | ---: |
| `base`, main `a65eb90` | (eight runs through the day: 32.50 M to 33.11 M, median 32.56 M) | 6.51 | 32.56 M | 91.52 M | 384.6 K |
| `head1` | the first build that passed `test-direct` and gave the corpus's objects | 7.69 | 39.11 M | 131.91 M | 323.7 K |
| `h2off` | a backslash in code is no failed check of the scan unless a quote follows it; the directive lines' `#` by a carry in the block's own masks | 7.66 | 38.97 M | 129.93 M | 314.2 K |
| `h2t0` | ... and the window's lexer asks for the text one step of the scan ahead (first-level cache) | 7.49 | 38.04 M | 130.28 M | 313.2 K |
| `h2t1` | (the same into the second level) | 7.56 | 38.35 M | 130.27 M | 314.1 K |
| `h2far` | (the same two steps ahead) | 7.54 | 38.39 M | 130.27 M | 314.2 K |
| `h3nocs` | ... and the walk back to a line's start passes a comment's bytes a block at a time | 7.43 | 37.61 M | 128.89 M | 313.6 K |
| `h3` | ... and a block of nothing but comments' bytes is passed by the window's lexer by its words alone | 7.38, 7.44 | 37.36 M, 37.58 M | 124.44 M | 326.8 K |
| `hf` | ... and a long name its bucket holds compared where it is set aside; the scan's rare part without its escapes and parities for a block with no quote, apostrophe or backslash; a macro call's plain identifiers from the resolved window; a skipped group's directives passed by their first letter | 7.30, 7.29 | 36.80 M, 36.84 M | 121.54 M | 331.8 K |
| `base7`, main `5fec6ce` | (four runs: 32.41 M to 32.66 M) | 6.51 | 32.55 M | 91.51 M | 383.8 K |
| `hf8` | ... and a line comment spliced with blanks leaves; a small unit's table of names starts at 2,048 buckets with its pages asked for at once; the look-ahead never asks past the text's last byte | 7.28, 7.30 | 36.83 M, 36.88 M | 121.41 M | 329.4 K |
| `hf9` | **as built:** ... and the quotes' parity by a deposit and a subtraction for the carry-less multiply | **7.28, 7.26** | **36.76 M, 36.73 M** | 121.28 M | 328.4 K |

A prefetch into the second-level cache, or two steps ahead, is 0.3 M cycles worse than the first level's one step
ahead. Without the window's comment-only blocks the stage executes 4.5 M more instructions and takes 0.25 M cycles
more: the blocks were cheap already. Three variants were meant and not measured for want of the machine (the scan's
step at 64 and at 512 blocks, both built; the rare part without its plain path).

The product's own count of the compile, as the 9700X job takes it (`BUSTER_HOST_ARCH=znver5`, Release, no debug
information, `measure-compile --runs 3`; `results/f12-measure-compile.out`): 240,910,536 user instructions (three
runs: 240,913,584, 240,910,536 and 240,910,532), 84.8 M user cycles and 17.13 ms for the process, where main's
baseline is 211,270,258 instructions (`tools/ci/compile-instructions.txt`): 14.0% more. (`hf8`'s tree counted
241,040,200, `results/f8-measure-compile.out`.) The hosted count of the compile (`tools/ci/compile-count.sh check`,
run in the container) moves by +5.82%: 38,283,269 to 40,510,021, and a one-function unit's from 78,952 to 104,532.

## By function

`perf record -e cycles:u`, 31 compiles, a sample every 20,011 events. `results/f11-prof-{base7,hf8}-cycles-all.txt`
(`scripts/fullprof.sh`) list every symbol; `results/prof-*.txt` and `results/f8-prof-*-cycles.txt` (`scripts/prof.sh`,
`par.sh`) are the earlier builds' and these two's with the symbols of 0.4% and more. The front's functions, each
build's samples scaled to its stage's counter (million cycles a compile; `hf8`, whose pass A has the multiply that
`hf9`'s deposit replaces, 0.1 M cycles of its 4.99 M):

| | `base7` | `hf8` | |
| --- | ---: | ---: | ---: |
| pass A: `fast_scan_blocks` 4.23, `fast_scan_block_bytes` 0.31, `fast_pp_scan_at` 0.29, `fast_scan_step` 0.16 | | 4.99 | +4.99 |
| a skipped group: `fast_pp_skip_inactive`; `fast_pp_skip_group` | 2.53 | 0.89 | -1.64 |
| the window's lexer, `fast_pp_lex_window` | 5.59 | 5.67 | +0.08 |
| the drain, `fast_pp_drain` | 9.84 | 10.13 | +0.29 |
| the names past the loop: `fast_ident_intern` 1.81, `fast_ident_lookup` 0.72; `fast_ident_find` 1.07, `fast_ident_lookup` 1.16 | 2.53 | 2.23 | -0.30 |
| the expansion engine: `fast_pp_run_calls`, `fast_pp_expand_buffer`, `fast_pp_try_expand_nonfunc`, `fast_pp_try_expand_ex`, `fast_pp_paste`, `fast_pp_call_collected` | 3.53 | 3.86 | +0.33 |
| a macro's call in a window: `fast_pp_window_macro`, `fast_pp_window_convert`, `fast_pp_window_goto`, `fast_pp_window_scalar`, `fast_pp_window_event` | 3.08 | 3.29 | +0.21 |
| a directive's line: `fast_pp_handle_define`, `fast_pp_handle_directive`, `fast_pp_read_tok`, `fast_pp_read_line`, `fast_pp_eval_if_line`, `fast_pp_finish_directive`, `fast_pp_apply_op`, `fast_pp_handle_include`, `fast_pp_include_candidate`, `fast_guard_lookup` | 4.07 | 4.26 | +0.19 |
| `fast_lex_one`, `fast_lex_number`, `fast_lex_string` | 1.00 | 1.03 | +0.03 |
| the stage (the functions under 0.08 M each are the rest) | 32.54 | 36.86 | +4.32 |

The sampler was throttled (33,000 and 36,000 samples in these two, of the 125,000 the period asks for; the earlier
profiles' reports were saved without their headers), and a function's share moves between two profiles of one
build by more than two runs' counters do: `base7`'s skip of inactive groups is 2.53 M here and 1.26 M by
`results/f8-prof-base7-cycles.txt`'s share, and `base`'s was 2.8 M by `results/prof-base-cycles.txt`'s.
(`results/f11-prof-*-cycles-all.log` have no counters: the harness's own share the counters' registers with the
sampler, and a first pair of these profiles taken with them on was thrown away.)

`results/annot-head1-*.txt` (`scripts/annot.sh`) has `head1`'s samples by instruction for the scan, the window's
lexer and the drain. What they say:

- **Pass A is the text's first reader, and waits for it.** The scan's common loop is 45 instructions and took 22
  cycles a block (60% of `fast_scan_blocks`'s samples over its 137,000 common blocks), spread evenly over its
  instructions: it reads 64 bytes in less time than memory delivers them. Today's front pays the same wait inside its
  lexer, behind the lexer's work. Asking for the text one step ahead from the window's loop (where the work is) took
  0.9 M cycles off; making the scan's own work smaller (the failed blocks, the directive lines' walk) took almost
  none until then (`head1` to `h2off`: 2 M instructions, 0.14 M cycles).
- **The rare part of a block** (a quote, an apostrophe, a backslash, a `#` or a `//` outside block comments: 24,492
  blocks, 15,397 of them with a `#` and none of the others) took 76 cycles a block in `head1`.
- **The window's lexer** is 175 instructions a block, 40 cycles, as the prototype's (which the redesign's record
  measured at 40 cycles a block of the text it read). It reads 126,848 blocks where the prototype read 73,000: the
  headers' text, a directive line's own window (12,749 of a compile's 19,887 windows) and each window's first
  block again. Today's front has the same windows for its directive lines.
- **The names** are 272,151 lookups in the loop (12 to 13 cycles each) and 30,211 set aside (16,259 longer than 16
  bytes, 13,839 of them now compared where they are set aside; the rest new names or a bucket's third).
- **The drain** (the resolve loops, the copies, the expansion's frames) is the same 10 M cycles in both fronts.

So the two-pass front as built pays for pass A (5.0 M cycles after the changes above, and 0.9 M for the walk along
its list, against the 2.5 M of today's skip of inactive groups, which they replace) and gets nothing back from
pass B: the window's lexer without its stops costs what today's with them does, and the names' loop what today's
cache does. The redesign's record already had the prototype at 16.19 M cycles beside today's 15.1 M for the main
file's text; the events it replayed from a recording are here the product's own.

## What a compile does (counts)

A build with counters (`tools/` has none of it: a few `+= 1` lines), one compile of the unit:

| | |
| --- | ---: |
| scans started (a file's first, or a reader where the scan had no words) | 232 |
| scan steps (256 blocks), slides of the buffer | 810, 308 |
| blocks by the vector kernel; by the byte machine | 162,903; 418 (1,498 in `head1`) |
| the scan's rare blocks: plain (no quote, apostrophe or backslash); full | 15,397; 9,095 |
| windows; a directive line's | 19,887; 12,749 |
| blocks the windows' lexer reads; of nothing but comments' bytes | 126,848; 39,677 |
| raw tokens in windows | 749,993 |
| names resolved in the loop; set aside; long; long compared where set aside | 272,151; 30,211; 16,259; 13,839 |
| runs copied to the stream; events | 25,002; 16,333 |
| tokens by `fast_lex_one` at the drain's level | 1,866 |
| skipped groups; their directive lines; read past the first letter | 2,692; 9,290; 5,583 |

## Small units

Every unit of the frozen musl (1,355, a process a unit, the harness) and Lua 5.4.8's 35 units ten times over, each
loop under `perf stat` (`scripts/small.sh`, `par.sh`); a one-function unit with no include 1,000 times
(`results/f8-tiny.c`).

| loop | build | user cycles | instructions | kernel cycles | page faults | time |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| musl's 1,355 units | `base7` | 1.922 G | 5.250 G | 1.709 G | 394,360 | 660 ms |
| | `hf7` | 2.512 G (+30.7%) | 6.707 G (+27.8%) | 1.934 G (+13.2%) | 566,320 | 807 ms (+22.3%) |
| | `hf8` | 2.330 G (+21.2%) | 6.636 G (+26.4%) | 1.817 G (+6.3%) | 398,901 | 753 ms (+14.0%) |
| Lua's 35 units, ten times | `base7` | 1.727 G | 4.197 G | 0.889 G | 133,535 | 474 ms |
| | `hf7` | 2.127 G (+23.2%) | 5.247 G (+25.0%) | 0.989 G (+11.2%) | 207,117 | 564 ms (+19.1%) |
| | `hf8` | 2.065 G (+19.6%) | 5.242 G (+24.9%) | 0.963 G (+8.3%) | 134,684 | 548 ms (+15.7%) |
| a one-function unit, 1,000 times | `base7` | 330.0 M | 682.5 M | 756.1 M | 215,609 | 199 ms |
| | `hf7` | 418.6 M (+26.9%) | 861.6 M (+26.2%) | 823.3 M (+8.9%) | 265,643 | 227 ms (+14.1%) |
| | `hf8` | 368.9 M (+11.8%) | 817.0 M (+19.7%) | 797.9 M (+5.5%) | 210,662 | 213 ms (+7.2%) |

(`results/f8-small-*.txt`; one loop each. The day's first pair, `results/f1-small-*.txt`, had musl's units at 1.931 G
user cycles by `base` and 2.515 G by `hf`, and Lua's at 1.741 G and 2.134 G: a loop repeats within half a percent.)

The same loops by the tree as its pull request has it (`results/f12-small-*.txt`, `scripts/par9.sh`):

| loop | build | user cycles | instructions | kernel cycles | page faults | time |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| musl's 1,355 units | `base7` | 1.922 G | 5.250 G | 1.705 G | 394,355 | 659 ms |
| | `hf9`, as built | 2.320 G (+20.7%) | 6.625 G (+26.2%) | 1.820 G (+6.7%) | 398,923 | 752 ms (+14.1%) |
| Lua's 35 units, ten times | `base7` | 1.733 G | 4.197 G | 0.903 G | 133,529 | 477 ms |
| | `hf9`, as built | 2.062 G (+19.0%) | 5.233 G (+24.7%) | 0.934 G (+3.5%) | 133,994 | 543 ms (+13.6%) |
| a one-function unit, 1,000 times | `base7` | 334.5 M | 682.7 M | 768.6 M | 218,244 | 202 ms |
| | `hf9`, as built | 367.2 M (+9.8%) | 815.7 M (+19.5%) | 793.5 M (+3.2%) | 210,645 | 212 ms (+5.0%) |

`hf` and `hf7` are the tree before the small units' changes, which came from what the first reading showed. In the
container the change was written in (no hardware counters; page faults and sampled time,
`scripts/small-local.sh`), musl's units by `hf7`'s source took 419 page faults a unit where main takes 291:

- **The names' table was made again two to five times a unit.** A unit of musl's has 670 to 6,325 names (1,423 the
  median; 480 units up to 1,280, 1,132 up to 2,560), and the predefines and keywords alone are 500. From 2^8 buckets
  the table doubled 3,815 times over the 1,355 units, each time into a new block; from 2^11, 230 times.
- **A page that is read before it is written faults twice.** A lookup reads a bucket and then writes its slot, so
  each page of a table took the zero page's fault and then its own: 73 faults a unit in `fast_ident_find` for a
  table of 32 pages and what the entries and spellings take. The block is now asked for whole (`madvise`,
  `MADV_POPULATE_WRITE`), which takes no fault: 298 page faults a unit there, and on the 9700X the loop's faults are
  main's again (398,901 and 394,360).
- **The look-ahead asked past the file.** The window's loop asks for the text 16 KB ahead, and a header is shorter:
  every block asked for an address with no page behind it. It now asks no further than the text's last byte.

What is left is the front's own work on text that is mostly directive lines. A unit of musl's by function, in
thousands of instructions a unit (`perf record -e instructions:u` over the loop, `scripts/tinyprof.sh`,
`results/f9-prof-musl-*`; 3,825 for `base7` and 4,851 for `hf8` in all):

| | `base7` | `hf8` |
| --- | ---: | ---: |
| the window's lexer, `fast_pp_lex_window` | 353 | 752 |
| pass A: `fast_scan_blocks`, `fast_scan_block_bytes`, `fast_pp_scan_at` | | 354 |
| a skipped group: `fast_pp_skip_inactive`; `fast_pp_skip_group` | 186 | 137 |
| a directive's line: `fast_pp_handle_directive`, `fast_pp_handle_define`, `fast_pp_read_tok`, `fast_pp_read_line`, `fast_pp_eval_if_line` | 882 | 1,080 |
| the names: `fast_ident_intern`, `fast_ident_lookup`; `fast_ident_find`, `fast_ident_lookup`, `fast_ident_intern_cstr`, `fast_ident_grow`, `memcmp` | 617 | 583 |
| `fast_pp_drain`, `fast_pp_window_convert` | 481 | 587 |
| `fast_lex_one`, `fast_lex_number`, `fast_lex_string` | 119 | 159 |
| `memmove` | 45 | 87 |

The window's lexer is the largest part of the difference, and it is the windows' count: a unit of musl's is 1,504
windows, 1,087 of them a directive line's, of 35 bytes and 6 tokens each on average, and each lexes the whole blocks
its bytes stand in: 2,273 blocks for 52.7 KB of text, 2.8 times its 824 blocks, and about 235 instructions a window
around them (a build with counters in the container). The directive lines read from the window they stand in, one
window for a block's lines, is what would take this away; it was not built (the step keeps today's handlers, which
read a line through a window of its own). Pass A reads the text a second time, and a header a unit includes again
is scanned again: 2.5 files and 28.6 KB a unit of the 98 KB of files a unit reads (`bits/alltypes.h`).

(`results/f9-prof-tiny-*`, the one-function unit's loop under the same sampler, is no profile: each process is six
to eight periods of the sampler long and executes the same instructions, so every process is sampled at the same
points.)

## The same stream

Run in the cloud container the change was written in (4 cores, `tools/`), on `hf8`'s tree, against main `5fec6ce`;
and again on the tree as its pull request has it, by the `vector` target's build (`tools/recheck.sh`,
`results/container/recheck.txt`: the objects, `test-direct --differential`, pass A against its second reading, the
token streams, and 60,000 more random texts through both fronts, 36,363 whole streams by both with 2 that differ,
both a skipped group's string that a splice carries on, `cases/fuzz-skipped-string-*`). The deposit and subtraction
give the multiply's word for 300 million random words (`tools/parity/prefix_parity.c`). The call graph's check, the
smoke commands and `test-direct`'s unity under the sanitizers ran on that tree too
(`results/container/final-tree-call-graph-smoke-sanitizers.txt`).

- **Objects** (`tools/one.sh`, `dir.sh`, `musl.sh`, `sq.sh`, `verify-objects.sh`: the change's `build/compiler` and
  main's, `-c`, with each side's bail log): `sqlite3.c`; musl's 1,355 units with its build's options (1,011 the
  direct path's); the 4,793 C files under buster's `tests/` (323 the direct path's). Every object, every byte of
  standard output and errors, every exit status and every reason to leave the direct path is the same.
- **`test-direct --differential`** on `tests/`: 4,793 files exit and print as with `--no-direct`, 323 the direct
  path's, as on main.
- **Token streams** (`tools/tokdump.c` around each tree's `c_direct_lex.c`, `tdone.sh`, `tall.sh`): names by their
  text, strings by their bytes, pooled numbers by their value, with the scan in steps of 256 blocks (the product's)
  and of 1, 2, 3 and 7. The same as main's for `sqlite3.c` and `shell.c`, 3,783 whole streams of `tests/`'s 4,793
  files, 1,339 of musl's 1,355 and 1,064 of the compiler's own 1,235 sources; the files that both fronts leave, both
  leave at every step (3 of them for another of their reasons where the step is 1 to 3 blocks).
- **Pass A against a second reading** (`tools/scan_check.c`: a forward byte machine over the whole text): 0 of
  4,000,000 random texts made of the bytes the scan decides on, and 0 of 12,257 files, differ in a word or a
  directive line, by steps of 256 and of 3 blocks. Run again after each change to the kernel.
- **Both fronts in one process on random texts** (`tools/frontfuzz.c`, `front_wrap.c`: main's front and the
  change's, each behind one function; texts of C's tokens, comments, literals, splices, directives, groups, macros
  and their calls, includes of four headers, 0 to 500 KB, each at the end of a mapping with an unreadable page after
  it; the change's front again by steps of 1, 2 or 3 and 4 to 63 blocks): 126,000 texts, 11.7 GB
  (`tools/fuzz-final.sh`). Both fronts gave a whole stream for 76,466 of them, and 3 of those differ: each a `u8`
  literal whose prefix ends the last block main's windows lex, which main reads as a name and a plain string (the
  table below). Both leave 37,868; only main leaves 414 (of the 394 in the three runs that say why, 279 a C23 quote
  after a name or a number in a skipped group, 39 a backslash before a blank there, 54 a group whose end the change
  finds); only the change leaves 10,266 (of the 9,761 in those runs, 9,755 a line comment spliced with blanks, 3 a
  group that has no end or an `#endif` too many by clang's reading too, 3 C23 doubts); main does not return for 986
  (an identifier of more than 64 KB). A build with `-fsanitize=address,undefined` ran 6,000 of them with no report.
  (`tools/final-checks.sh` ran the same three seeds first with an empty directory for the headers, so that every
  `#include` left: its lines in `results/container/verify-objects-and-final-checks.txt` are that run's.)
- **clang as a third reading** (`tools/clangcmp.sh`: the change's stream of a text against its stream of
  `clang -E -P`'s output for it): of the texts where the two fronts part, the change's stream is clang's in every
  one where both give a whole stream, and where only the change leaves, clang reports an error (a stray `#endif`, a
  group with no end) or warns (the line comment below) in all but the C23 doubts below.

**Where the two fronts part**, and why (`cases/` has a reduced text for each; `tools/reduce.py` made them):

| text | main | the change | clang |
| --- | --- | --- | --- |
| `__LINE__` after a string with line splices, where `fast_lex_one` lexed the string (a file's last 79 bytes; a macro's argument read a token at a time) | one short for each splice | the line | the line |
| a skipped group: a string that a splice carries on (`"\` then `\r\n`, or a backslash, blanks and a newline) with `/*` on its next line | takes the comment, and loses the group's end: fewer tokens with no word, or a stray `#endif` | the group ends at its own directive | as the change |
| a literal's prefix (`u8`, `L`, `u`, `U`) whose last byte ends the last block main's windows lex, its quote the first byte after it (`cases/prefix-at-last-window-block.c`: 64 of every 64 file sizes for a prefix at a block's end) | a name and a plain string: `const char* s = u8"..."` leaves the direct path for an unknown identifier | one literal | one literal |
| an identifier of more than 64 KB | does not return | leaves | compiles it |
| `//` comment that ends in a backslash, blanks and a newline | compiles the next line | leaves | takes the next line for the comment's, and warns |
| C23, a skipped group: a quote after a name's character, an escaped backslash after it on its line | leaves | stays | no digit separator there |
| a skipped group: a directive that is no conditional, a backslash and a blank after its name | leaves | stays (its first letter says it is none) | |
| a file's last 79 to 142 bytes | the windows' | `fast_lex_one`'s (the windows end at a block's first byte): a macro's call there goes by the engine and not by the windows' ready-made tokens, and `##` at a line's start is a token and no directive, as in main's last 79 | |

Not the change's, and found on the way: `__LINE__` in an argument of a macro call that spans lines is the line of
the call's `)` in both fronts, where the full pipeline and clang give the line it stands on
(`cases/line-in-multiline-call.c`); and a C23 `u8` string's type is `char[]` in both.

## Files

- `scripts/`: what ran on the host (`mk.sh`, `lock.sh`, `stage.sh`, `prof.sh`, `annot.sh`, `batch.sh`, `small.sh`,
  `tiny.sh`, `final.sh`, `last2.sh`, `last3.sh`, `par.sh`, `par9.sh`, `tinyprof.sh`, `fullprof.sh`; `push-tree.sh`
  ships a tree) and in the container
  (`mk-local.sh`, `run-local.sh`, `small-local.sh`). `/scratch` in them is the session's scratch directory.
  `final.sh` was stopped before its variants' runs, and `last2.sh` and `last3.sh` before any of theirs, when the
  lock's queue grew; `par.sh` took their place.
- `tools/`: the checks' sources and scripts as they ran in the container (`/home/user/buster` the change,
  `/home/user/buster-base` main, `/home/user/buster-oracle` main `a65eb90` with the two lines that count a string's
  splices in `fast_lex_one` and `fast_pp_read_tok`, so that the fuzzer's base agrees with clang on line numbers).
- `results/`: every reading (`tools/collect.sh` gathered them: the lock's lines that name its holder are left out,
  and so are empty files). `results/container/`: the container's runs on the last tree (the objects and
  `tools/final-checks.sh`, `tools/fuzz-final.sh` with the smoke commands and each seed's log, `test-direct`'s unity
  under the sanitizers, `tools/sanitizers/`: its one failure is the test that runs the driver, which the unity alone
  is not).
- `cases/`: the reduced texts, and the three texts of the last runs that differ (`fuzz-prefix-*`).
