# Step 4 of register allocation: values stay in registers over calls when that is cheaper (buster#6460)

25 and 26 December 2026. Timings are from the Ryzen 7 9700X, under its lock. The [design's record](../wavefront-registers-5620-2026-12-25/README.md) has the prototype and the first timings.

**speedtest1 runs in 4.3% to 4.4% fewer user cycles, and Lua's scripts in 0.6% to 1.6% fewer.** RAD's `radbin` and `radlink` stay within 0.6% of `main`. One Lua script, `calls`, reads 3.4% slower in builds that differ in placement only, which is the number of stores in a loop and not the code's quality.

## Run time

User cycles against `main`, mean over twelve builds with its standard error, three runs of each. "Seeded" builds differ in placement and in the number of stores, "plain" ones only in placement. Both sides give the same output, and `radlink` and `radbin` the same files.

| `main` of | Builds | Lua, 5 scripts | speedtest1 | `radbin` | `radlink` | `calls` alone |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| **26 December,** `1ddb37edc` | seeded | -1.6 ±0.4 | **-4.3 ±0.2** | -0.6 ±0.5 | +0.2 ±0.3 | -0.8 ±1.6 |
| | plain | -0.6 ±0.3 | **-4.4 ±0.2** | -0.5 ±0.4 | -0.3 ±0.3 | +3.4 ±1.3 |
| 25 December, `4d91690cb` | seeded | -1.6 ±0.3 | -4.6 ±0.2 | -0.6 ±0.3 | -0.1 ±0.4 | -2.1 ±1.7 |
| | plain | -1.1 ±0.3 | -4.5 ±0.2 | -0.9 ±0.3 | 0.0 ±0.4 | +3.3 ±1.4 |
| 25 December, `fcf4b60ad`, only the designed rules | seeded | -1.7 ±0.3 | -3.0 ±0.2 | -0.7 ±0.3 | -0.1 ±0.4 | -3.2 ±1.3 |
| | plain | -0.3 ±0.3 | -2.8 ±0.2 | -1.1 ±0.3 | -0.9 ±0.5 | +6.3 ±1.3 |

Raw: [raw/seeded.txt](raw/seeded.txt) and [raw/plain.txt](raw/plain.txt), and the same in [raw/25-december](raw/25-december) and [raw/as-designed](raw/as-designed). `scripts/gapstable.py FILE H=head` makes the table.

**The designed rules alone weren't enough.** The prototype itself, put on this `main`, read 2.9% ±0.2 for speedtest1 in plain builds and the new code 2.5% ±0.1 ([raw/as-designed/speedtest1-plain.txt](raw/as-designed/speedtest1-plain.txt), arms `R` and `H`), against 3.8% on the design's `main`. `sqlite3VdbeExec` has 279 values over calls, and with more of them alive than registers the late ones went to memory. Two rules more give the registers that calls destroy to the values that lose most:

| Instructions, % of `main` | speedtest1 | `radbin` | `radlink` | Lua |
| --- | ---: | ---: | ---: | ---: |
| Prototype | -2.63 | -1.03 | -0.76 | -1.81 |
| As designed | -2.68 | -1.04 | -0.87 | -1.89 |
| And a value that gives up its register may move | -2.90 | -1.05 | -0.94 | -1.92 |
| **And one may take such a register from the value that loses least** | **-4.25** | -1.05 | -0.94 | -1.92 |

[raw/instructions.txt](raw/instructions.txt) has the loads and stores as well, from callgrind.

### `calls`: the control

Lua's `calls` takes about 119 M or 130 M cycles, and nothing in between. In plain builds `main` is in the fast state at all 12 placements and the new code at 7. A few stores without a purpose in `luaD_precall`, which the script calls in its loop, move either one from one state to the other. Twelve placements, nine rounds ([raw/calls-stores.txt](raw/calls-stores.txt), `scripts/callstab.py`):

| Stores added | 0 | 1 | 2 | 3 | 4 | 8 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `main` | 0 | | +8.6 ±0.5 | | +9.3 ±0.5 | +11.6 ±0.5 |
| New code | +3.1 ±1.3 | **-0.5 ±0.8** | +7.7 ±0.5 | +8.2 ±0.7 | +8.3 ±0.4 | |

The new code runs 2.3% fewer instructions there. With the other side's `ldo.o` linked in, `main` reads +5.4 ±1.4 and the new code +1.1 ±0.9, so the state follows that file's code. [raw/calls-by-function.txt](raw/calls-by-function.txt) has the cycles by function: the slow state costs 17 M in `luaV_execute` and gives 6 M back in `luaD_precall`.

## Against buster#6484

[buster#6484](https://github.com/buster14a/buster/pull/6484) builds the same step on its own, by the designed rules without the two further ones. Both are measured against `main` at `64f3782a4`: #6484's head `2e1f4f408` merged into it, which changes nothing in its sources, and [#6485](https://github.com/buster14a/buster/pull/6485) at `1b61f37a6`. Twelve builds of each kind, two runs of each, arms rotated within one hold.

| | #6484 | #6485 |
| --- | ---: | ---: |
| **speedtest1,** seeded builds | -2.7% ±0.2 | **-4.3% ±0.2** |
| speedtest1, plain | -3.2% ±0.2 | **-4.5% ±0.2** |
| Lua, five scripts, seeded | -2.1% ±0.3 | -2.0% ±0.4 |
| Lua, plain | +0.3% ±0.5 | **-0.9% ±0.3** |
| Lua's `calls` alone, plain | +5.6% ±1.2 | +3.9% ±1.5 |
| `radbin`, seeded and plain | -0.6% ±0.2, +0.3% ±0.3 | -0.9% ±0.2, **-1.0% ±0.4** |
| `radlink`, seeded and plain | -0.2% ±0.3, -0.2% ±0.3 | -0.3% ±0.4, +0.4% ±0.4 |
| Instructions: speedtest1, `radbin`, `radlink`, Lua | -2.4%, -1.0%, -0.7%, -1.2% | **-4.3%,** -1.1%, -0.9%, **-1.9%** |
| **Compile time:** `sqlite3.c` | +0.5% | +0.3% |
| Lua's 33 files | +0.4% | +0.6% |
| `raddbg` | **+3.4%** | +0.5% |
| c-testsuite | **+1.5%** | +0.5% |
| Lines changed in the compiler | 684 added, 200 removed | 2,170 added, 395 removed |

Compile time is user and kernel cycles at `-O2`, the mean of four placements and six rounds. #6484's own sweep covered SQLite and its shell, where it stays within 1%. Raw: [raw/against-6484](raw/against-6484), made by `scripts/9700x/match.sh`; `scripts/ps5tab.py` makes the table of compile times.

**The `calls` control holds for this pair too:** the drivers of the control write the same 1,623 objects as `64f3782a4` and `1b61f37a6`.

## Compile time

**The final sweep is still running** (26 December). Its table and raw samples follow here.

**By commit,** user cycles of 25 December, mean of four placements (0, 528, 1584 and 2640) against `main` at `4d91690cb`. Lua's 33 files are compiled one by one here. The price pass has become faster since:

| | `sqlite3.c -O2` | Lua |
| --- | ---: | ---: |
| `main` | 198 M | 171 M |
| 1. K-LiveDCE's variables in rows of one word | -4.0 M | -0.8 M |
| 2. Less work in K-RA for the same code | -1.6 M | +0.2 M |
| 3. Step 4 as designed | +5.6 M | +1.3 M |
| 4. The two further rules | +1.1 M | -0.3 M |
| **Together** | **+1.1 M** | **+0.4 M** |

**A table that moved the peak cost more than all code changes.** The first sweep with the two further rules read +1.8% for the c-testsuite on average and +2.9% at its slowest placement, before them +0.5%. The counters showed 3 to 4 page faults and 0.5 M kernel cycles more in each run. That is one more page of 2 MiB: every function got room for a table that few use, and that moved the peak from 24.3 to 26.4 MiB. `scripts/rss.py` shows it in seconds, without the 9700X. Now the table gets its room where it's made.

**On top of buster#5692** step 4 cost more than on the `main` before it, since both save some of the same work: `raddbg` read +0.81% there instead of +0.52%, and +1.1% at one placement. User cycles by function on the 9700X, thousands for one compile of `raddbg` ([raw/on-5692](raw/on-5692)):

| | `main` with #5692 | Step 4 | Difference |
| --- | ---: | ---: | ---: |
| Prices over calls (`wf_b2_soa_ra_over_calls`) | 2,118 | 5,922 | +3,804 |
| Prices of slots, and the second table | 0 | 6,393 | +6,393 |
| List and placing of stores and loads | 0 | 2,996 | +2,996 |
| Loop weights of values (`wf_b2_soa_ra_ensure_weights`) | 8,197 | 68 | -8,129 |
| K-LiveDCE's variables | 20,708 | 18,514 | -2,194 |
| All of the compiler | 557,505 | 561,266 | +3,761 |

`buster#7cd416be2` takes away part of that without changing an object: no gathers in the price passes, rows by eight words, whole vectors when a block is copied. And K-RA gives its working memory back. The code generator's peak stands on what B2 leaves, so it falls by a fifth, from 51.6 to 40.5 MiB in `raddbg`'s largest function (`main`: 50.1), and in `sqlite3.c`'s from 8.0 to 6.1 (7.5). `scripts/mkmem.sh` and `mem.py` print it by function.

**Without hardware counters** `scripts/timer` times K-RA's parts over a dump of the IR, or samples them with a timer signal every 251 us. At 23 us the signals themselves were all that it measured.

**The slots' prices** went through all operations with the full rule, 59 instructions for four of them, though one name in sixteen counts. First listing those names and then applying the rule to sixteen of them at a time gives the same prices.

## Checks

- **Prices and places against the prototype:** with the designed rules, all 41,011 values of SQLite, Lua, musl, the c-testsuite and RAD's units had the prototype's two prices and its place (`scripts/places.py`). The two further rules change places on purpose.
- **`wf_opt_b2_test`:** 41,818 generated functions over 3,185,704 inputs match the IR, 53,224 of them natively. 95,448 values over calls have the prices that their operations say. `--faults` finds all 1,144 reads of a register that a call destroyed.
- **Planted faults:** 23 changes of the allocator and of K-LiveDCE, one at a time (`scripts/mutants.py`). All are caught, and the unchanged control isn't.
- **Csmith:** seeds 20001 to 21200, 1,047 programs compared at `-O0` to `-O3`, none wrong. **YARPGen** at the pinned revision: seeds 1 to 1400, 1,096 right, 26 refused as listed, none wrong.
- **`wf_gates`** in full, with `equiv`, `msan`, `tsan` and `csmith`.

## What didn't work

| Idea | What came out |
| --- | --- |
| Leaving prices out where the first block calls and at most five values are over a call | Only 290 functions with 16,252 of `sqlite3.c`'s 212,419 operations, so nothing to save |
| A kept value has to save more than 1, 4 or 10 instructions | speedtest1 -2.62%, -2.37% and -2.13% of the instructions instead of -2.68%, Lua -1.76%, -1.21% and -1.18% |
| Prices only in functions with loops | speedtest1 -2.33%, `radbin` -0.21%, and only 0.7 M cycles of `sqlite3.c`'s compile time saved |
| Bounds before the exact prices when a register is taken | Slower than asking for the price at once |
| Rows of several words for functions with more than 64 variables in K-LiveDCE | The same objects, but 27.6 M cycles instead of 18.6 M in `raddbg` for that pass: RAD's loops nest deeply and are settled again and again |
| K-LiveDCE's variables in functions with more than 64 of them, in sweeps over the blocks that need a turn instead of settling each loop first | 10% fewer turns in `raddbg`, 23% more in `sqlite3.c`: a nest costs about six turns a block either way |
| The rows of those functions padded to whole vectors, so that no store is masked and the next block can read it at once | No difference in `raddbg`: 8.48 M cycles both ways |
| Going back to a loop's last block within a pass of the live-in sweep | `raddbg` +1.0% of the whole compile for loops of up to 16 blocks, although the blocks had 14% fewer turns, and +1.4% for any loop. [buster#6482](https://github.com/buster14a/buster/pull/6482) has the two passes that do work |

## Files

- `scripts/vary.py` lets a tree's `buster-wf-opt` vary placement and stores by a seed, `vbuild.sh` builds the four programs with it, `cbuild.sh` the control's, and `9700x/hold-v.sh` and `9700x/hold-calls.sh` run them.
- `scripts/pads.sh`, `ps5.sh` and `9700x/ps5.sh` time whole corpora at four placements with counters, `evr.sh` and `evdp.py` by function, `zl5.sh` and `zl3.py` by line. `rss.py` has the peak memory by corpus.
- `scripts/cgall.sh` and `cgsum.py` count the generated programs' instructions, `fncmp.py` compares them by function, `hotslots.py` by slot.
- `scripts/same.sh` compares all 1,623 objects of two drivers.
