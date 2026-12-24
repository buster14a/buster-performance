# Two ways to inline a call in buster-wf-opt: which one ships (buster#6090)

2026-12-23, Ryzen 7 9700X. **B, the copy, ships.** It compiles in 9.4% fewer cycles than A over the six rows, its programs run no slower, and it needs less
memory. The rules below were pushed before the first timing (commit `69e1b9dd10`), and are unchanged.

**`both-methods.patch` is what the comparison timed. `step-2.patch` is what buster#6090's second step ships,** until buster#6103 is on `main`.

## Result

**Compile time,** M cycles of user and kernel, mean of three placements. The last column is a second copy of B's executable, the control.

| | Without an inliner | A | **B** | B to A | Lowest and highest | Control to A |
| --- | ---: | ---: | ---: | ---: | --- | ---: |
| `raddbg_main.c`, setting 1 | 677.2 | 695.4 | **684.2** | 0.984 | 0.983 to 0.985 | 0.986 |
| `radbin_main.c`, setting 1 | 168.2 | 185.0 | **174.6** | 0.944 | 0.942 to 0.946 | 0.944 |
| `lnk.c`, setting 1 | 249.4 | 268.8 | **257.3** | 0.957 | 0.955 to 0.959 | 0.958 |
| `sqlite3.c`, setting 2 | 229.9 | 407.8 | **341.8** | 0.838 | 0.837 to 0.840 | 0.838 |
| Lua, 33 files, setting 2 | 157.4 | 213.9 | **190.8** | 0.892 | 0.888 to 0.895 | 0.893 |
| `raddbg_main.c`, setting 2 | 678.9 | 1,304.0 | **1,082.9** | 0.831 | 0.827 to 0.833 | 0.832 |
| **Geomean** | | | | **0.906** | | 0.907 |

**Run time** of programs built at setting 2, M user cycles, mean of four placements (0, 16, 32 and 48 bytes in front of the code):

| | A | **B** | B to A | Lowest and highest | Control to A |
| --- | ---: | ---: | ---: | --- | ---: |
| speedtest1 | 1,666.4 | **1,644.1** | 0.987 | 0.982 to 0.992 | 0.985 |
| Lua, `arithmetic` | 247.9 | 248.7 | 1.003 | 0.980 to 1.033 | 1.003 |
| Lua, `calls` | 137.5 | 137.9 | 1.003 | 0.983 to 1.021 | 1.015 |
| Lua, `closures` | 404.0 | 405.1 | 1.003 | 0.990 to 1.022 | 0.999 |
| Lua, `strings` | 273.7 | 271.7 | 0.993 | 0.959 to 1.034 | 0.996 |
| Lua, `tables` | 315.1 | 300.7 | 0.959 | 0.847 to 1.008 | 0.966 |

**Peak memory,** MiB, medians of five runs:

| | `main` | Without an inliner | A | **B** |
| --- | ---: | ---: | ---: | ---: |
| `raddbg_main.c`, setting 1 | 230.0 | 181.2 | 188.9 | **187.2** |
| `radbin_main.c`, setting 1 | 107.7 | 75.0 | 82.9 | **81.0** |
| `lnk.c`, setting 1 | 109.4 | 76.9 | 84.9 | **83.0** |
| `sqlite3.c`, setting 2 | 102.3 | 67.3 | 89.4 | **87.4** |
| Lua, setting 2 | 74.6 | 45.4 | 51.4 | **49.5** |
| `raddbg_main.c`, setting 2 | 232.3 | 183.8 | 232.2 | **228.9** |

By the rules: both methods pass every check and need less memory than `main`. A's code is 1.4% slower on speedtest1. B leads by 9.4% and is behind nowhere, so it wins.

**Where A's cycles go:** its own lowering of the tokens, spread over all of B1, and more variables. Both methods end up with nearly the same IR (1.53 M rows with A and
1.49 M with B for `raddbg_main.c` at setting 2), but A binds each parameter as a variable, and those that live across blocks cost B2 more. One function of buster#6103,
`wf_b2_soa_dce_homes_fixpoint`, takes 20% of B's compile there and 24% of A's. Its author has the numbers. Without it A would still be behind.

**What this says about the next steps:** setting 2 is far beyond the budget of buster#6090's later steps. B adds 49% to `sqlite3.c`'s cycles and 69% to its code. Limits
for small functions have to be much lower than 192 tokens.

## What both had to pass

- **At both settings,** at `-O1` to `-O3` with `--opt-verify`: the 152 fixtures of `tests/wavefront/values` against clang, and RAD's own tests.
- **At setting 2:** c-testsuite, SQLite's and Lua's tests in `wf_gates`. At setting 1 those programs have no call to inline.
- **At setting 1:** `wf_gates`' `self`, `opt` and `san`, with the sanitizers.
- **Without a size limit:** 300 Csmith programs. B gets all 255 right that clang's `-O0` and `-O2` agree on. A gets 255 of 256 right and refuses one, for a full table of string literals.

## What is compared

Both methods take the body of a callee in place of a call, in the optimizing path's B1:

- **A, lower again:** B1 reads the callee's tokens a second time, where the call stands.
- **B, copy:** the callee's finished IR rows are copied into the caller.

They share everything else: which functions may go into others, the order, the checks, and the place where a call becomes a body
(`c_wavefront_opt_inline.c`). Both are built on buster#6103's head `1a9bbb76a` with `main` at `9dd989d2e`, the commit of buster#6166, and the
fixes of the two bugs that this work found in them (the scratch register reported on buster#6103, and buster#6199).

Two settings:

1. **`always_inline` functions only.** This is what ships in this step.
2. **Small functions too,** of up to 192 tokens with the bodies in them. It doesn't ship yet. It is here because the choice has to hold for the
   later steps of buster#6090. The plan said 128 rows; tokens replace them because a body's rows depend on the method, and both have to inline the
   same calls.

**Both inline the identical list of calls.** `scripts/takes.sh` compares the traces:

| Calls that take a body | `metagen` | `radbin` | `radlink` | `raddbg` | SQLite | Lua |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Setting 1 | 453 | 612 | 784 | 868 | 0 | 0 |
| Setting 2 | 1,079 | 4,265 | 6,717 | 20,288 | 8,033 | 1,071 |

## How the timing decides

1. **To take part,** a method passes every check and needs at most 1.10x of `main`'s peak memory.
2. **Run time should be equal.** If one method's code is more than 1% slower on speedtest1, or 2% on a Lua script, that gets fixed first. If it can't be,
   that method loses.
3. **One number decides:** the geomean of compile cycles, user and kernel, over six rows. They are `raddbg_main.c`, `radbin_main.c` and `lnk.c` at the
   first setting, and `sqlite3.c`, Lua and `raddbg_main.c` at the second.
4. **The lower one wins** if it leads by more than 1% and is nowhere more than 2% behind. Otherwise at least 5% less peak memory decides, then the
   smaller change.

Medians of 25 interleaved rounds in three placements, with a second copy of one build as the control. `radbin`'s run time is reported, but doesn't count
until buster#6086 is fixed.

The rules are those of the plan that the owner approved on 2026-12-23, in buster#6090.

## B since then

The timing showed that B's own cost was too high for `always_inline` alone: 1.0% to 3.8% of the compile over no inliner, at a limit of 64 rows for a body. The next version was one method in one file, on
the same base, with 32 rows. It cost no compile time (M cycles, user and kernel, mean of three placements, `tables-final.txt`):

| | B now | Without an inliner | To B now | B now, second copy |
| --- | ---: | ---: | ---: | ---: |
| `raddbg_main.c` | 675.7 | 677.5 | 1.003 | 1.000 |
| `lnk.c` | 250.0 | 249.9 | 1.000 | 1.000 |
| `sqlite3.c` | 230.1 | 230.2 | 1.001 | 0.998 |
| `radbin_main.c` | 168.4 | 168.4 | 1.000 | 1.000 |
| Lua | 155.6 | 156.3 | 1.004 | 1.001 |
| `raddbg_server_main.c` | 91.3 | 91.3 | 1.000 | 1.000 |
| `metagen_main.c` | 71.6 | 71.7 | 1.002 | 1.000 |

What changed:

- **A body has at most 32 rows of its own, not 64.** The bodies between the two are operations on 32-byte vectors, which live in memory until buster#6125.
- **Functions are looked at when a call of them is met,** not all at the start, and the tables have small pages.
- **The value of a body's only `return`** is the call's value. Before, each structure went through one more object.

Bytes of `.text` of RAD's programs:

| | `metagen` | `radbin` | `radlink` | `raddbg` | `raddbg_server` |
| --- | ---: | ---: | ---: | ---: | ---: |
| Without an inliner | 145,030 | 656,638 | 1,071,664 | 3,506,720 | 217,341 |
| B now | 141,206 | 651,762 | 1,072,752 | 3,503,536 | 215,805 |
| | -2.6% | -0.7% | +0.1% | -0.1% | -0.7% |
| B now with 64 rows | 153,574 | 671,522 | 1,094,320 | 3,523,296 | 228,173 |
| | +5.9% | +2.3% | +2.1% | +0.5% | +5.0% |

**Random programs with every function inlined,** compared with clang: 547 of YARPGen's (seeds 41 to 740) and 344 of Csmith's (6001 to 6400, `wf_opt_diff csmith --inline`) are right at `-O1` to `-O3`, and none is wrong.
7 more of Csmith's have a body over the limit of 131,072 rows.

## No size limit

**David decided to follow clang and GCC.** Neither has a size limit for `always_inline` functions. `scripts/limits/limits.sh` counts the calls that they leave: none at `-O0` to `-O3`, with clang 23.1.8 and GCC 13.3, of a
function with 3,000 statements, of one with loops and a `switch`, and of `_mm256_*` wrappers. So every body of one block is inlined. Bodies with several blocks that have a definition to call wait for the third step:
inlining them too makes `radlink` 35.8% larger.

M cycles, user and kernel, mean of three placements, 25 rounds (`tables-no-limit.txt`, `raw/no-limit/`):

| | No limit | Second copy of it | 32 rows | Without an inliner | No limit to none |
| --- | ---: | ---: | ---: | ---: | ---: |
| `raddbg_main.c` | 676.0 | 676.0 | 676.0 | 677.7 | 0.998 |
| `lnk.c` | 251.7 | 251.6 | 250.3 | 249.5 | 1.009 |
| `radbin_main.c` | 168.8 | 168.7 | 168.4 | 168.0 | 1.005 |
| `raddbg_server_main.c` | 91.9 | 92.1 | 91.3 | 91.4 | 1.005 |
| `metagen_main.c` | 72.0 | 72.1 | 71.6 | 71.5 | 1.008 |

**Then the code of 32-byte vectors got smaller.** They live in memory, and B1 aligned each of their objects to 32 bytes at run time, with five instructions. It reads and writes them 16 bytes at a time, so the alignment only matters
where the program sees the address. Elsewhere it is gone, and `_mm256_xor_si256` has 21 rows instead of 39. Bytes of `.text`, to the same tree without an inliner:

| | `metagen` | `radbin` | `radlink` | `raddbg` | `raddbg_server` |
| --- | ---: | ---: | ---: | ---: | ---: |
| No limit | 153,574 | 671,522 | 1,109,008 | 3,523,296 | 228,173 |
| | +5.9% | +2.3% | +3.5% | +0.5% | +5.0% |
| No limit, aligned only where it shows | 135,526 | 644,370 | 1,081,856 | 3,496,144 | 210,125 |
| | -6.6% | -1.9% | +1.0% | -0.3% | -3.3% |

`step-2.patch` is this version, against buster's `main` at `81b11189a` with buster#6103's head `1a9bbb76a`: buster's branch `claude/lucid-fermi-y3u12k` at `d8cdbe715`. **It compiles four of RAD's five programs faster than the same tree
without it.** M cycles, user and kernel, mean of three placements (0, 1,056 and 1,584 bytes, which are three places in a cache line), 25 rounds (`tables-no-limit-aligned.txt`, `raw/no-limit-aligned/`):

| | With the inliner | Second copy of it | Without | With to without | Instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| `raddbg_main.c` | 674.1 | 673.9 | 678.5 | 0.994 | 0.997 |
| `lnk.c` | 250.7 | 250.4 | 249.1 | 1.007 | 1.007 |
| `sqlite3.c` | 229.7 | 229.7 | 229.8 | 0.999 | 0.997 |
| `radbin_main.c` | 167.2 | 167.4 | 168.3 | 0.993 | 0.994 |
| `raddbg_server_main.c` | 90.5 | 90.0 | 91.4 | 0.991 | 0.994 |
| `metagen_main.c` | 70.9 | 71.0 | 71.9 | 0.985 | 0.990 |

The next section has the timing against buster's `main`.

## The pull request against `main`

**Every corpus compiles faster than on `main`, at every placement,** once the module gives a finished function's rows back. Buster's `20f2e6ae9` over its base `07992c42d`, `wf_bench --sweep` with
`buster-wf-opt -O2`, eight placements, 25 rounds, identity `120104ef86bd6c22` ([`pr-final/sweep.md`](pr-final/sweep.md), [`pr-final/manifest`](pr-final/manifest), samples in `pr-final/raw/sweep/`, which
`ARCHIVED.tsv` says how to get):

| | Mean of the placements | Fastest | Slowest | `main` again | Peak memory, MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| `radbin_main.c` | 0.9675 | 0.9609 | 0.9738 | 0.9992 | 65.3 instead of 74.4 |
| `sqlite3.c` | 0.9803 | 0.9774 | 0.9844 | 0.9986 | 58.1 instead of 67.7 |
| `raddbg_main.c` | 0.9816 | 0.9787 | 0.9851 | 1.0010 | 153.5 instead of 180.7 |
| `lnk.c` | 0.9817 | 0.9763 | 0.9877 | 1.0009 | 67.3 instead of 75.8 |
| `shell.c` | 0.9818 | 0.9799 | 0.9842 | 1.0000 | |
| Lua | 0.9943 | 0.9914 | 0.9966 | 1.0011 | |

**Where it was lost before.** The first version, below, was 0.9% slower on `lnk.c`. A profile by function (`scripts/prof9.sh`, every 150,011 user cycles) had it at 0.998 of `main`'s user cycles, so the loss was
in the kernel: 26.2 M cycles instead of 25.1 for the same tree without the inliner (`raw/no-limit-aligned/`). The module kept the IR rows of every function until the unit's end, in two arrays of 16 bytes a row, and with the inliner each array began one more huge page
there. Clearing one takes about 0.55 M cycles.

**What releasing the rows is worth,** M cycles at one placement, user and kernel apart, 15 to 25 rounds (`scripts/user-kernel.py pr-final/raw/arms/compile.*.t.p0.txt`). `f` is the first version, `r` releases rows with
huge pages for as many as the unit has tokens for, `s` releases them with small pages only, `t` with huge pages for what the longest body needs. That ships, with B1's tables for
the unit's identifiers counted as well:

| | `main` | `f` | `r` | `s` | `t` | `t` to `main` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `lnk.c` | 219.1 + 24.5 | 217.3 + 25.3 | 215.8 + 23.2 | 215.7 + 24.0 | 216.6 + 23.5 | 0.984 |
| `raddbg_main.c` | 581.8 + 51.6 | 577.8 + 51.7 | 574.5 + 47.0 | 577.1 + 50.8 | 575.0 + 46.8 | 0.981 |
| `radbin_main.c` | 140.2 + 23.7 | 138.4 + 23.4 | 137.8 + 21.7 | 137.5 + 22.3 | 137.5 + 22.0 | 0.972 |
| `metagen_main.c` | 55.1 + 17.0 | 53.6 + 16.9 | 53.4 + 16.8 | 53.5 + 16.0 | 53.5 + 16.3 | 0.965 |
| `sqlite3.c` | 210.3 + 16.0 | 209.6 + 15.8 | 208.0 + 15.9 | 208.9 + 13.8 | 208.5 + 14.0 | 0.984 |
| Lua | 107.8 + 48.1 | 107.7 + 48.4 | 107.4 + 47.5 | 107.1 + 47.2 | 107.7 + 47.6 | 0.996 |

The objects are the same with and without it, also when released rows are overwritten with garbage (120 objects of RAD, SQLite and Lua at `-O1` to `-O3`).

**After the sweep** buster's `415a62edc` marks functions that return twice by their declaration. It is neutral: 0.993 to 1.002 of `20f2e6ae9`'s cycles, where a second copy of that one reads 0.995 to 0.998, and at most
0.09% more instructions (`pr-final/raw/arms/compile.*.u.p0.txt`, arms `u`, `v` and the copy `w`).

## The first version against `main`

Buster's `4bafae535` (step 2 on buster#6103 as it landed) over its base `626b6db2c`. Code size and run time below hold for the final version too, whose objects are the same.

**Compile time:** `wf_bench --sweep`, `buster-wf-opt -O2`, eight placements, 25 rounds, identity `64e55a2ac4095183` ([`pr/sweep.md`](pr/sweep.md), [`pr/manifest`](pr/manifest), samples in `pr/raw/sweep/`, which `ARCHIVED.tsv` says how to get):

| | Mean of the placements | Fastest | Slowest | `main` again |
| --- | ---: | ---: | ---: | ---: |
| `radbin_main.c` | 0.9937 | 0.9879 | 0.9987 | 1.0008 |
| `shell.c` | 0.9950 | 0.9911 | 0.9998 | 1.0001 |
| `raddbg_main.c` | 0.9961 | 0.9901 | 1.0016 | 0.9996 |
| `sqlite3.c` | 0.9992 | 0.9950 | 1.0041 | 0.9997 |
| Lua | 0.9993 | 0.9952 | 1.0020 | 0.9997 |
| `lnk.c` | **1.0088** | 1.0021 | **1.0137** | 1.0000 |

**`lnk.c` is over buster's 1% gate,** at two of eight placements, 1.0115 and 1.0137. One thing makes it slower: BLAKE3's portable compression, 56 rounds of one `always_inline` function, now stands in both functions that
use it, as with clang. That is 16.7 KB of code, and `lnk.c`'s whole code grows by 10.3 KB. clang needs 3.1 to 3.3 KB for each of the two, we need 8.3 and 8.9: a rotation takes five instructions, because `buster-wf-opt` has
no rotate, and the state stays in memory.

**Code,** bytes of `.text`:

| | `metagen` | `raddbg_server` | `radbin` | `raddbg` | `radlink` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `main` | 142,082 | 213,277 | 645,263 | 3,550,784 | 1,047,984 |
| With the inliner | 132,546 | 206,029 | 633,011 | 3,539,968 | 1,058,272 |
| | -6.7% | -3.4% | -1.9% | -0.3% | +1.0% |

**Run time,** user cycles, mean of three placements (0, 16 and 32 bytes in front of the code), 9 rounds for the loops and 25 for `radbin` (`pr/tables-run.txt`, `pr/raw/run/`). The loops go over 4 KiB (`scripts/loops.c`):

| Cycles a vector | `main` | With the inliner | The same loop with operators | clang -O2 |
| --- | ---: | ---: | ---: | ---: |
| `_mm_xor_si128`, `_mm_add_epi8` | 21.3 | **2.1** | 2.1 | 1.3 |
| `_mm_cmpeq_epi8`, `_mm_movemask_epi8` | 17.2 | **2.2** | 2.2 | 1.1 |
| `_mm256_cmpeq_epi8`, `_mm256_movemask_epi8` | 44.0 | **15.9** | | 1.2 |
| `_mm256_add_epi32` over an array | 65.5 | **28.6** | | 1.2 |

`radbin --rdi` on its own debug information takes 627.2 M cycles instead of 639.1 M (0.981, a second copy of the same program 0.992).

**Peak memory,** MiB: `lnk.c` 79.1 instead of 74.8, `raddbg_main.c` 183.4 instead of 183.2, `sqlite3.c` 66.6 as before.

## How it was run

- **The code** is `both-methods.patch`: both methods behind `BUSTER_WF_INL_METHOD` and `BUSTER_WF_INL_SETTING`. It applies to buster#6103's head `1a9bbb76a` merged into
  `main` at `9dd989d2e`, with the conflict solved as [the comment on buster#6166](https://github.com/buster14a/buster/pull/6166#issuecomment-8001201398) says, and buster `31e579b82` on top.
  A is `c_wavefront_opt_inline_again.c`, B `c_wavefront_opt_inline_copy.c`.
- **Builds:** `scripts/build-arms.sh` in a cloud container (clang 23.1.8), for the Zen 5 host target, with 0, 528 and 1,056 bytes of padding. `scripts/build-progs.sh` builds speedtest1
  (SQLite 3.53.2) and Lua 5.4.8 with each.
- **Runs:** `scripts/queue2.sh` with `plan-ab2`: 13 holds of the host's lock, 13 to 49 seconds each. `scripts/hold.sh` runs the arms in turn, 25 rounds and a warm-up, every second round
  backwards, each arm from a fresh copy of its executable, on CPU 2 under `perf stat`.
- **Placements:** both knobs of buster's guide had the same value, so the hot functions moved: B1's `wf_sink_walk_body` starts at bytes 0x740, 0xc80 and 0xf10 of its page in B. The first two have the
  same place in a cache line.
- **Arms:** `a1` and `b1` are A and B at setting 1, `a2` and `b2` at setting 2, `c1` and `c2` second copies of B's files, `n0` the same tree without an inliner, `m0` `main` at `9dd989d2e`.
- `scripts/med2.py raw/*.txt` makes `tables.txt`. Each file in `raw/` has the SHA-256 of its executables, the kernel and the load, and a line for each run: arm, round, exit status, cycles
  (user, kernel), instructions (user, kernel), mispredicts.
