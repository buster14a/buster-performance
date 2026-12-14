# Line comments a mask, names' slots fetched ahead, the identifier table's growth by blocks: the RAD Debugger's units on the 9700X

buster#3743's sixth round for the RAD Debugger's units on the tape path, three changes in one pull request (linked from [#3743](https://github.com/buster14a/buster/issues/3743)):

1. **Line comments become a mask in the block lexer.** A line comment was an *event*: the block was cut at its `//`, a scalar scan found the newline, and the next block started there. Now a line's first `//` outside the block comments, and its newline (or the text's end), give the comment's bytes by two subtractions, and a comment that reaches the block's end is carried into the next block. Where a comment's bytes would change what the events do (a `/*` in it, a splice, a backslash the block's end may hide), its `//` is an event as before.
2. **The identifier table grows 16 slots at a time**: the ids by one gather, the names' hashes, then the insertions in the old order, the pair's first or second slot taken without a branch.
3. **The lexer fetches a name's pair of slots eight names ahead** (`_mm_prefetch`), its hash made then.

Over eight code placements the five units take **2.0% fewer user cycles and 1.8% less time**, each of them 1.0% to 4.0% fewer cycles. `sqlite3.c` takes 0.7% fewer cycles and runs 4.8% more instructions. Every object is the same bytes.

The units are the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/) (raddebugger `5b0d5f6`), compiled from `raddebugger/build` with its `options.sh`. Release builds for `znver5`, timed under the 9700X's lock on CPU 2, with the house's scripts ([`bp-ab.sh`](scripts/bp-ab.sh), [`bp-shifts.sh`](scripts/bp-shifts.sh); [`ab-sum.py`](scripts/ab-sum.py) and [`ab-sweep.py`](scripts/ab-sweep.py) sum them). Each sweep is five rounds at each of eight placements (`./build.sh shifts`, `c_tape.c` moved by 0 to 3,696 bytes). Each figure is the mean of the placements' medians.

## What the units spend (main 9180aa77e)

- **Profiles** ([`bp-prof.sh`](scripts/bp-prof.sh); [metagen](profiles/metagen_main.report), [raddbg_server](profiles/raddbg_server_main.report), [raddbg](profiles/raddbg_main.report), [`<immintrin.h>` alone](profiles/prof-main6/im.report)). `front_lex_text` (the block lexer) is 18%, 17% and 22% of the units' cycles, and 25% of a unit of `<immintrin.h>` alone. `tape_idents_grow` is 2.6% of `metagen_main.c`. The kernel is 10 to 18%: by entry point ([`bp-kern.sh`](scripts/bp-kern.sh), [metagen](profiles/kern-main6/)), faults 32% of it, `openat` 13%, `read` 13%, `madvise` 11%. The faults come mostly from the generator's id-indexed tables ([`bp-pf.sh`](scripts/bp-pf.sh), [by code](profiles/pf-main6/)).
- **The intrinsic headers.** Every unit includes `<immintrin.h>`: 138 of clang's headers, 3.12 MB (`arm_neon.h` aside, which `__has_include` no longer reads). Of that, 1.13 MB (36%) is comments, 627 KB is directive lines (3,473 `#define`s, 1,188 conditionals), and there are 5,187 static inline functions. A unit of `<immintrin.h>` alone takes 17.5 M user cycles for 20.8 M, about 30% of `metagen_main.c`.
- **What a system header's items cost** ([`synth_headers.py`](scripts/synth_headers.py), [`bp-synth.sh`](scripts/bp-synth.sh); [main](9700x/synth-main7/)). There are 10,000 of each, and the figure is user cycles beyond an empty unit's 0.43 M. A lazy function-like `#define` costs 285 cycles. A false `#ifdef` group with its one line costs 287. A static inline function costs 1,036. A Doxygen comment line costs 97, which is **3.3 cycles a byte**.
- **The table's growths** ([`growtime.patch`](scripts/growtime.patch), [`bp-growt.sh`](scripts/bp-growt.sh), [timings](9700x/grow-timing.txt)). The three growths of a small unit move 34,401 names. Their loops take 1.1 M TSC ticks, about 45 core cycles a moved name. Populating and clearing their pages takes another 0.5 to 0.8 M ticks.

## The line comments' mask

| synthetic unit, user cycles ([main](9700x/synth-main7/), [lines](9700x/synth-lines/)) | before | after |
| --- | ---: | ---: |
| 10,000 Doxygen comments in a system header (1.49 MB) | 5.30 M | 2.31 M |
| their instructions | 20.3 M | 9.7 M |
| the empty unit | 0.43 M | 0.43 M |
| `#define`s, functions, `#ifdef`s | the same within 0.6% | |

Against `main` 6297a6f08 (`main7`), eight placements ([readings](9700x/sweep-lines/runs.tsv), [summed](9700x/sweep-lines/summary.txt)):

| unit | user cycles, before | after | | instructions, before | after |
| --- | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 52.13 M | 50.74 M | -2.7% | 149.4 M | 146.2 M |
| `raddbg_server_main.c` | 59.54 M | 58.20 M | -2.3% | 169.0 M | 165.9 M |
| `radbin_main.c` | 94.67 M | 93.41 M | -1.3% | 290.3 M | 287.6 M |
| `lnk.c` | 112.47 M | 111.29 M | -1.0% | 319.2 M | 317.0 M |
| `raddbg_main.c` | 333.80 M | 332.87 M | -0.3% | 1,225.5 M | 1,230.5 M |
| the five | 652.61 M | 646.50 M | -0.9% | | |
| `sqlite3.c` | 68.63 M | 68.98 M | +0.5% | 163.4 M | 165.3 M |

`sqlite3.c` has no line comment outside its block comments and strings. Its 1.9 M more instructions are the mask's test in each block, about 13 instructions a block. `front_lex_text` grew by 59 instructions, with 22 more stack references. Its cycles over the placements are within their spread.

## The identifier table: growth by blocks and slots fetched ahead

Against `main` 9180aa77e (`main6`), eight placements, user cycles of the five units:

| change | the five | each unit | `sqlite3.c` | instructions |
| --- | ---: | --- | ---: | --- |
| growth by blocks ([sweep](9700x/sweep-grow/summary.txt)) | -0.32% | -0.2% to -0.7%, mispredictions -21 K to -42 K | +0.0% (no growth) | +0.2 M to +0.4 M |
| slots fetched 8 names ahead, ring of hashes ([sweep](9700x/sweep-ahead/summary.txt)) | -1.00% | -0.8% to -1.3% | -0.86% | +4.8 M (`metagen`) to +33.1 M (`raddbg`), `sqlite3.c` +7.0 M (+4.3%) |
| both ([sweep](9700x/sweep-both/summary.txt)) | -1.27% | -1.1% to -1.6% | -0.88% | |
| 16 hashes, then 16 lookups ([sweep](9700x/sweep-ahead2/summary.txt), [patch](scripts/ahead2-block-form.patch)), not kept | +0.00% | mispredictions +20 K to +100 K | | |

## All three ([`all-src.patch`](scripts/all-src.patch), the pull request's compiler sources)

Against `main7`, eight placements ([readings](9700x/sweep-all/runs.tsv), [summed](9700x/sweep-all/summary.txt)). The twelve rounds at the default placement are [here](9700x/ab-lines/summary.txt).

| unit | ms, before | after | | user cycles, before | after | | instructions, before | after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 11.02 | 10.65 | -3.3% | 52.13 M | 50.04 M | -4.0% | 149.4 M | 150.5 M |
| `raddbg_server_main.c` | 12.51 | 12.11 | -3.2% | 59.50 M | 57.38 M | -3.6% | 169.0 M | 170.5 M |
| `radbin_main.c` | 19.62 | 19.13 | -2.5% | 94.63 M | 91.98 M | -2.8% | 290.3 M | 294.1 M |
| `lnk.c` | 22.93 | 22.41 | -2.3% | 112.48 M | 109.66 M | -2.5% | 319.2 M | 324.9 M |
| `raddbg_main.c` | 66.71 | 66.07 | -1.0% | 332.96 M | 329.48 M | -1.0% | 1,225.5 M | 1,259.1 M |
| the five | 132.79 | 130.37 | -1.8% | 651.71 M | 638.53 M | -2.0% | | |
| `sqlite3.c` | 13.66 | 13.57 | -0.7% | 69.32 M | 68.83 M | -0.7% | 163.4 M | 171.3 M |

Every unit's range over the placements lies below `main`'s, except `sqlite3.c`, whose ranges overlap: 67.98 to 69.37 M after, 67.98 to 70.23 M before.

## Correctness

- **The objects are the same.** The five units' objects, plain and `-g`, and `sqlite3.c`'s were compared in a cloud container against `main` at the same base, compiled one right after the other (`lnk.c` has `__TIME__`). All were the same bytes. Every bp-ab run also hashes both builds' objects.
- **`test-tape`'s line comments' sweep.** Comments of 0 to 139 bytes from one place in their line, so that the comment's end, a splice's backslash and the space before its newline fall at every place in a block, then a comment of 37 bytes from each of 64 places. Each is written in eleven shapes: plain, spliced, spliced before a carriage return, holding `/*`, `//*`, holding `*/`, a CRLF line, `//` inside a block comment, `#define ADD 1 //` plain, spliced and with `/*`, and the text's last bytes without a newline. Each unit is compiled at the windows' sizes too, and `run` must give clang's result. A backslash with a space before its newline must leave the unit.
- **Faults** ([`faults.py`](scripts/faults.py); [first round](faults/first.txt), [second](faults/second.txt)). Fifteen were planted, one at a time, in the mask and its carry. In the first round, against a sweep whose places stepped by 8, four survived: a splice's backslash as a block's last byte, a budget ending inside a carried comment, `//` inside a block comment, and every `//` taken as its line's first. Two of the plants did not build. In the second round the sweep covered every place, compiled at the windows' sizes, and held the block-comment shape: 14 were caught. The one left, every `//` taken as its line's first, changes nothing observable. The mask then leaves each later `//` out, that `//` is an event, and the event's scan ends the comment correctly. It costs time only.
- **The fuzzer** ([`lines_fuzz.py`](scripts/lines_fuzz.py)). It writes random units dense in comments: line comments holding `/*`, `*/`, quotes, `#`, Doxygen backslashes, bytes past ASCII and trigraph-like text, with splices, CRLF and a spaced splice, block comments holding `//`, strings holding `//` and `/*`, directives with trailing comments, and a last line without a newline. `main` and the change compile each, plain, with `-w`, and with `-w -g`: the status, what was printed, the reason for leaving and the object must be the same. That gave 12,000 units with the mask alone ([outputs](fuzz/)) and 3,000 with all three changes, about 74% of them written by the path. None differ.

## The counts CI holds

- **The 9700X's instruction gate** (the step "Hold sqlite3.c's compile to its instructions' baseline", run here as it runs there, [`measure-count.sh`](scripts/measure-count.sh), [output](9700x/instruction-count.txt)): `main` 1c43124ad reads 163,375,955 user instructions for `--tape -c sqlite3.c`, the pull request's tree 171,253,719 (+4.82%). The pull request writes that count in `tools/ci/compile-instructions-tape.txt`.
- **The pull requests' count of executed statements** (`tools/ci/compile-count.sh check`, run in a cloud container against `main` 1c43124ad, [output](9700x/compile-count-check.txt)): the default compile moves +0.000%, the tape compile +3.256%, which the pull request states in `tools/ci/compile-count/tape/confident-goldberg-m5qhqi.txt` (+3.26).
- **Merged with `main` 08215d023** (after #3820's first payback, buster#3942, which wrote its own count): `main` reads 163,235,943 and the pull request merged with it 171,113,140 (+4.82%, [output](9700x/instruction-count-merged.txt)), the count the pull request's merge writes; the tape compile's statements move +3.280% against that `main` ([output](9700x/compile-count-check-merged.txt)), within half a percent of the +3.26 stated. The merged tree's objects are `main`'s, the five units' and `sqlite3.c`'s, plain and `-g`.
