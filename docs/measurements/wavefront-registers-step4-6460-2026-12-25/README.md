# Step 4 of register allocation: values stay in registers over calls when that is cheaper (buster#6460)

25 and 26 December 2026. Timings are from the Ryzen 7 9700X, under its lock. The [design's record](../wavefront-registers-5620-2026-12-25/README.md) has the prototype and the first timings.

**speedtest1 runs in 4.8% to 5.6% fewer user cycles than on today's `main`.** Lua's scripts, `radbin` and `radlink` stay within 1% of it. One Lua script, `calls`, reads 5.8% slower in builds that differ in placement only and 2.5% faster in those that also differ in stores, which is the number of stores in a loop and not the code's quality.

## Run time

User cycles against `main`, mean over twelve builds with its standard error, three runs of each. "Seeded" builds differ in placement and in the number of stores, "plain" ones only in placement. Both sides give the same output, and `radlink` and `radbin` the same files.

| `main` of | Builds | Lua, 5 scripts | speedtest1 | `radbin` | `radlink` | `calls` alone |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| **26 December,** `8671b803c`, head `4b16ac570` | seeded | -0.7 ±0.5 | **-5.6 ±0.1** | -0.9 ±0.4 | -0.1 ±0.5 | -2.5 ±1.4 |
| | plain | +0.2 ±0.3 | **-4.8 ±0.2** | -0.2 ±0.4 | +0.1 ±0.5 | +5.8 ±1.4 |
| 26 December, `1ddb37edc` | seeded | -1.6 ±0.4 | -4.3 ±0.2 | -0.6 ±0.5 | +0.2 ±0.3 | -0.8 ±1.6 |
| | plain | -0.6 ±0.3 | -4.4 ±0.2 | -0.5 ±0.4 | -0.3 ±0.3 | +3.4 ±1.3 |
| 25 December, `4d91690cb` | seeded | -1.6 ±0.3 | -4.6 ±0.2 | -0.6 ±0.3 | -0.1 ±0.4 | -2.1 ±1.7 |
| | plain | -1.1 ±0.3 | -4.5 ±0.2 | -0.9 ±0.3 | 0.0 ±0.4 | +3.3 ±1.4 |
| 25 December, `fcf4b60ad`, only the designed rules | seeded | -1.7 ±0.3 | -3.0 ±0.2 | -0.7 ±0.3 | -0.1 ±0.4 | -3.2 ±1.3 |
| | plain | -0.3 ±0.3 | -2.8 ±0.2 | -1.1 ±0.3 | -0.9 ±0.5 | +6.3 ±1.3 |

Raw, in the table's order: [raw/8671b803c](raw/8671b803c), [raw/seeded.txt](raw/seeded.txt) and [raw/plain.txt](raw/plain.txt), [raw/25-december](raw/25-december) and [raw/as-designed](raw/as-designed). `main` got a new way to lower conditions between the first two rows ([buster#6502](https://github.com/buster14a/buster/pull/6502)), and this branch an order for stores and loads at the same place, which moves them in 72 of 1,623 objects. `scripts/gapstable.py FILE H=head` makes the table.

**The designed rules alone weren't enough.** The prototype itself, put on this `main`, read 2.9% ±0.2 for speedtest1 in plain builds and the new code 2.5% ±0.1 ([raw/as-designed/speedtest1-plain.txt](raw/as-designed/speedtest1-plain.txt), arms `R` and `H`), against 3.8% on the design's `main`. `sqlite3VdbeExec` has 279 values over calls, and with more of them alive than registers the late ones went to memory. Two rules more give the registers that calls destroy to the values that lose most:

| Instructions, % of `main` | speedtest1 | `radbin` | `radlink` | Lua |
| --- | ---: | ---: | ---: | ---: |
| Prototype | -2.63 | -1.03 | -0.76 | -1.81 |
| As designed | -2.68 | -1.04 | -0.87 | -1.89 |
| And a value that gives up its register may move | -2.90 | -1.05 | -0.94 | -1.92 |
| **And one may take such a register from the value that loses least** | **-4.25** | -1.05 | -0.94 | -1.92 |

[raw/instructions.txt](raw/instructions.txt) has the loads and stores as well, from callgrind.

### `calls`: the control

Lua's `calls` takes about 119 M or 130 M cycles, and nothing in between. In plain builds `main` is in the fast state at 11 of 12 placements and the new code at 3. A few stores without a purpose in `luaD_precall`, which the script calls in its loop, move either one from one state to the other. `main` at `8671b803c` against `4b16ac570`, twelve placements, nine rounds ([raw/8671b803c/calls-stores.txt](raw/8671b803c/calls-stores.txt), `scripts/callstab.py`):

| Stores added | 0 | 1 | 2 | 3 | 4 | 8 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `main` | 0 | | +7.6 ±0.7 | | +8.1 ±0.7 | +10.6 ±0.5 |
| New code | +5.3 ±1.2 | **-0.7 ±0.8** | +6.7 ±0.6 | +5.9 ±0.6 | +6.6 ±0.6 | |

The new code runs 2.3% fewer instructions there. With the other side's `ldo.o` linked in, `main` reads +5.9 ±1.0 and the new code -0.3 ±0.7, so the state follows that file's code. The same control on the code of 25 December read +8.6, +9.3 and +11.6 for `main` and -0.5 for the new code with one store ([raw/calls-stores.txt](raw/calls-stores.txt)). [raw/calls-by-function.txt](raw/calls-by-function.txt) has the cycles by function: the slow state costs 17 M in `luaV_execute` and gives 6 M back in `luaD_precall`.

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

**The sweep of the final code is within the limit:** `buster-wf-opt -O2` of `4b16ac570` over its base `8671b803c`, by `wf_bench --sweep` in three parts, four fresh copies a build and 25 rounds. The slowest placement of any corpus reads 1.0075.

| Corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | Mean | Slowest | `main` again | Copies of `main` apart |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 0.9981 | 0.9966 | 0.9933 | 0.9977 | 0.9946 | 0.9930 | 0.9972 | 0.9962 | **0.9958** | 0.9981 | 0.9984 | 0.84% |
| shell | 0.9965 | 0.9957 | 0.9907 | 0.9924 | 0.9912 | 0.9912 | 0.9922 | 0.9944 | **0.9930** | 0.9965 | 0.9987 | 0.79% |
| lua33 | 1.0010 | 0.9999 | 1.0029 | 1.0010 | 0.9966 | 0.9997 | 0.9934 | 0.9989 | **0.9992** | 1.0029 | 1.0031 | 0.92% |
| musl1336 | 0.9993 | 0.9974 | 1.0075 | 0.9988 | 0.9916 | 0.9921 | 0.9943 | 0.9918 | **0.9966** | 1.0075 | 0.9989 | 1.27% |
| ctest220 | 0.9852 | 0.9855 | 0.9937 | 0.9859 | 0.9895 | 0.9820 | 0.9631 | 0.9733 | **0.9823** | 0.9937 | 1.0058 | 1.30% |
| raddbg | 1.0025 | 0.9989 | 0.9982 | 0.9976 | 0.9993 | 0.9992 | 1.0010 | 1.0028 | **0.9999** | 1.0028 | 0.9990 | 0.58% |
| radbin | 0.9895 | 0.9890 | 0.9931 | 0.9937 | 0.9870 | 0.9889 | 0.9891 | 0.9901 | **0.9900** | 0.9937 | 0.9982 | 0.90% |
| lnk | 0.9955 | 0.9929 | 0.9965 | 0.9965 | 0.9950 | 0.9939 | 0.9964 | 0.9973 | **0.9955** | 0.9973 | 0.9995 | 0.45% |

Samples and manifests: [sweep](sweep). The commits behind `4b16ac570` leave `buster-wf-opt` bit for bit the same, for CI's target and for Zen 5 at the placements 0 and 2640.

### Small units: what brought them back

The sweep before, of `7d2994eff` against `7b7c81d0a`, missed the limit at one placement for Lua (1.0104) and the c-testsuite (1.0149), each timed twice: [its report and samples](raw/sweep-missed). The cost was spread over all functions, about 700 cycles for each. So the way back was what such inputs waste in `main` as well.

**The kernel clears a page of 2 MiB whole, however little of it is used.** `scripts/small-units/hugeuse.py` runs a driver with and without huge pages and counts the small pages that it touches in each. The c-testsuite got nine huge pages and touched 49 to 191 of 512 small ones in eight of them. Lua touched three in one of its ten.

Each idea alone and all together, on top of the joined liveness (below): user and kernel cycles against `main` at `7b7c81d0a`, medians of eleven rounds, mean of four placements ([raw/small-units](raw/small-units)):

| | Lua, 33 files | c-testsuite |
| --- | ---: | ---: |
| Step 4 (`d40913992`) | +0.83% | +0.51% |
| With liveness solved once | +0.75% | +0.62% |
| And huge pages for the code generator by each function's rows, not by the unit's longest list of tokens | +0.02% | -0.42% |
| Or no huge pages for a batch's tokens, unless a unit has 1 MiB | +0.12% | -1.35% |
| Or fewer places in two tables that are cleared for every unit | +0.46% | -0.39% |
| **All of them** | **-0.12%** | **-2.22%** |

All of them together on the other inputs, medians of six rounds: musl -2.15%, SQLite's shell -1.31%, `sqlite3.c` -0.11%, `raddbg` -0.03%. The objects are the same with each.

- **Lua's interpreter loop** needs 4.03 MiB in the code generator. Its 43,370 tokens asked for 14 MiB, and its 14,902 rows for 10. So a third huge page was cleared for the last 32 KiB. Now a row counts 256 bytes, which is what large functions take at least (250 to 400).
- **The two tables** had 3,584 places and more, one for each symbol that a unit may have. The fullest small unit of the corpora has 58 symbols for 443 places now, and none of 1,623 units needs a table to grow.
- Peak memory for Lua's files falls from 27.6 to 22.3 MiB, and for the c-testsuite from 24.4 to 19.1.

**Liveness solved once.** K-LiveDCE solved it for the variables, to find the writes that somebody reads, and then again for all values. If 64 bits are enough for all of them and every loop has one entry, the first solution has them all now. That's so in 4,072 of 7,841 functions. K-LiveDCE takes 3.3% less time for Lua, 3.9% for SQLite and its shell and 2.0% for `raddbg` (container, Intel). `scripts/joined` compares the rows with the general solver's: 129,268 blocks with 924,986 values, and no difference.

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
- **What is alive between blocks:** 20,000 functions of random rows, phis, variables and writes on random graphs, and 18 with exactly 63, 64 or 65 values between blocks, with the answers worked out from the definitions (`--self-test`).
- **Small units with many symbols:** `tests/wavefront/opt_exec/symbols.c` and sizes around the first table's. Six faults planted in the tables' growth are all caught (`scripts/mutants-symbols.py`).
- **Planted faults:** 56 changes of the allocator, of K-LiveDCE and of the order of moves, one at a time (`scripts/mutants.py`). 55 are caught, and the unchanged control isn't. The other one changes nothing: what the table of values adds to number 0, whose price nobody reads.
- **Csmith:** seeds 20001 to 24800, 4,179 programs compared at `-O0` to `-O3`, none wrong. **YARPGen** at the pinned revision: seeds 1 to 4200, 3,231 right, none wrong. The last 1,021 and 1,064 are with `4b16ac570`, the others with earlier commits of the branch. 86 of YARPGen's are refused at limits that `main` has as well: more than 64 parameters (buster#5607), an object of 2 GiB (buster#5311), and one program each whose data the linker can't reach and with a function too large for a tile.
- **`wf_gates`** in full on `4b16ac570`, with `equiv`, `msan`, `tsan` and `csmith`. The build for AVX2 hosts writes the same 1,623 objects.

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
- `scripts/small-units`: `arm.py` and `mk.sh` build each idea as an arm, `ps7.sh` puts a comparison in the 9700X's line and `ps7tab.py` makes its table. `est.py` sets each function's memory against the estimates, and `zero.sh` counts the bytes cleared by the place that asks.
