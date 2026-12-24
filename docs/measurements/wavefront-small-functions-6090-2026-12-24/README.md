# Which small functions `buster-wf-opt` inlines (buster#6090, steps 3 and 4)

2026-12-24, Ryzen 7 9700X. **RAD's linker takes 13% fewer cycles, `radbin` 18%, SQLite's speedtest1 10% and Lua's scripts 7%, for 5% to 14% more code.** Compiling takes 8% to 15% longer at `-O2` and 1% to 4% at `-O1`. `sqlite3.c` compiles in 219.2 M cycles, and the budget is 251.9 M. These are buster#6350's final numbers, in the last two tables of [the final code](#the-final-code); the rounds before them have the numbers that the rule was chosen by.

The rule that was chosen, in rows of the optimizer's IR. A call that is left in a body counts as 12 more:

| Where a body goes at `-O2` | Limit |
| --- | ---: |
| Anywhere | 24 |
| In a loop | 56 |
| Where all calls of it together add at most 100 rows | 96 |

At `-O1`, `-Os` and `-Oz` a body goes in only where the code gets no larger. No program's code grows by more than 0.1% there.

## The rules, written before the first run

2026-12-24, 08:00 UTC. David approved the plan: inlining ordinary functions may add up to 20% of code at `-O2` and `-O3`, and `-O1` stays about even.

**What is compared.** The inliner of buster#6267 takes ordinary functions too, up to a number of IR rows: 16, 24, 32, 48, 64 or 96. All arms are built from the same tree, `main` with #6267 and #6294 (#6086) in it, and differ in that number alone. The base is
the same tree without ordinary functions.

**What is timed.** On the Ryzen 7 9700X, user cycles, medians of at least 5 rounds in rotated order, at two placements:

1. `radlink`, which links 241 Windows objects
2. `radbin --rdi`
3. SQLite's speedtest1, size 25
4. Lua's five scripts (`arithmetic`, `calls`, `closures`, `strings`, `tables`), as their geometric mean

**Which number wins at `-O2` and `-O3`.**

1. All outputs have to be the same as the base's and clang's.
2. No program's code may grow by more than 20%: `.text` of `lnk.c`, `radbin_main.c`, `raddbg_main.c`, `sqlite3.c`, and of Lua's files together.
3. `sqlite3.c` has to compile within 251.9 M cycles, user and kernel together (#6090's budget; 221.8 M on 2026-12-24).
4. Of the rest, the lowest geometric mean of the four programs' cycles to the base wins. Between two that are within 1% of each other, the one with less code.

If one of RAD's files compiles more than 20% slower than on the base, David decides.

**At `-O1`, `-Os` and `-Oz`** a body is only taken where the code gets no larger, so there is nothing to choose. The check is that no program's code grows by more than 1%.

**Refinements** (a weight for each kind of row, functions with one call, known arguments, a limit for each caller) are compared with the winner in the same way, one at a time. One stays only if it makes the geometric mean at least 0.5% better, or the code at
least 1% smaller at the same speed.

**Known before:** on 2026-12-24 I ran `radlink` and `radbin` with 24 and 64 rows on top of #6267 alone (`wavefront-inline-programs-6090-2026-12-24`): 19% and 11% fewer cycles with 24, 25% and 30% with 64, for 4% and 14% to 20% more code.
SQLite and Lua haven't been run with it.

## The rounds

Each round compares its rules with the same compiler without small functions. Cycles of the four programs are the mean of two placements (0 and 16 bytes in front of the code), as ratios. A rule is written as rows anywhere - rows in a loop - rows that all
calls may add - limit for those - limit for a `static` function's only call - rows for each call that is left. "Mean" is the geometric mean of the four programs.

**1. Limits alone** (`raw/1-limits`). Larger bodies help less and less:

| Up to N rows, anywhere | `radlink` | `radbin` | speedtest1 | Lua | Mean |
| --- | ---: | ---: | ---: | ---: | ---: |
| 16 | 0.935 | 0.921 | 0.939 | 0.994 | 0.947 |
| 24 | 0.889 | 0.884 | 0.919 | 0.995 | 0.921 |
| 32 | 0.890 | 0.890 | 0.911 | 0.985 | 0.918 |
| 48 | 0.874 | 0.824 | 0.913 | 0.931 | 0.884 |
| 64 | 0.881 | 0.815 | 0.888 | 0.919 | 0.875 |
| 96 | 0.837 | 0.783 | 0.884 | 0.917 | 0.854 |
| clang -O2 | 0.481 | 0.383 | 0.694 | 0.659 | 0.539 |

**2. More where it pays** (`raw/2-rules`): a higher limit in loops, and for functions with few calls. As fast as 64 rows everywhere, but `sqlite3.c` took 272 to 307 M cycles. The last row is out for its code as well.

| Rule | `radlink` | `radbin` | speedtest1 | Lua | Mean | `sqlite3.c`, M cycles | Code: `lnk.c`, `radbin`, `raddbg`, `sqlite3.c`, Lua |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 16-48-50-96-4000-0 | 0.886 | 0.913 | 0.899 | 0.933 | 0.908 | 285.4 | +9%, +11%, +15%, +14%, +7% |
| 24-48-50-96-4000-0 | 0.867 | 0.822 | 0.894 | 0.959 | 0.884 | 290.2 | +12%, +12%, +15%, +16%, +9% |
| 24-48-100-96-96-0 | 0.885 | 0.830 | 0.909 | 0.923 | 0.886 | 271.9 | +12%, +12%, +15%, +15%, +14% |
| 24-48-100-96-4000-0 | 0.858 | 0.828 | 0.891 | 0.917 | 0.873 | 297.2 | +13%, +12%, +16%, +18%, +14% |
| 24-64-100-96-4000-0 | 0.863 | 0.831 | 0.877 | 0.920 | 0.872 | 307.4 | +15%, +14%, **+23%**, **+23%**, +14% |

**3. A cheaper inliner** (`raw/3-cheaper`). One scan of the tokens instead of one for each call, plans that a function keeps for all its calls, and no look ahead where the arguments say nothing. The same rules cost 11 to 20 M cycles less:

| Rule | `radlink` | `radbin` | speedtest1 | Lua | Mean | `sqlite3.c`, M cycles | Code |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 24-24-50-96-96-0 | 0.893 | 0.903 | 0.932 | 0.952 | 0.920 | 246.3 | +4%, +3%, +6%, +8%, +4% |
| 8-48-50-96-96-0 | 0.918 | 0.857 | 0.928 | 0.931 | 0.908 | 249.1 | +8%, +10%, +13%, +8%, +5% |
| 8-48-75-96-96-0 | 0.918 | 0.834 | 0.918 | 0.928 | 0.899 | 252.9 | +8%, +10%, +14%, +10%, +8% |
| 16-48-50-96-96-0 | 0.881 | 0.827 | 0.927 | 0.924 | 0.889 | 252.4 | +9%, +11%, +14%, +10%, +5% |
| 24-48-100-96-96-0 | 0.858 | 0.818 | 0.917 | 0.924 | 0.878 | 261.2 | +12%, +12%, +14%, +14%, +11% |
| 24-48-100-96-4000-0 | 0.858 | 0.816 | 0.929 | 0.905 | 0.876 | 276.7 | +13%, +11%, +15%, +16%, +10% |

**4. Calls that are left count** (`raw/4-calls`). A function that calls others spends its time there, so inlining it saves a smaller share. **The third row is the one that ships:** it's as fast as the first with a third less added code, and within the budget.

| Rule | `radlink` | `radbin` | speedtest1 | Lua | Mean | `sqlite3.c`, M cycles | Code |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 24-48-100-96-96-0 | 0.864 | 0.817 | 0.915 | 0.925 | 0.879 | 260.0 | +12%, +12%, +14%, +14%, +11% |
| 16-56-75-96-96-12 | 0.891 | 0.823 | 0.923 | 0.930 | 0.891 | 247.0 | +5%, +6%, +12%, +7%, +4% |
| **24-56-100-96-96-12** | 0.862 | 0.812 | 0.911 | 0.926 | **0.877** | 251.5 | +8%, +7%, +13%, +9%, +5% |
| 28-56-100-96-96-12 | 0.863 | 0.812 | 0.904 | 0.922 | 0.874 | 251.9 | +9%, +7%, +14%, +10%, +5% |
| 24-56-100-96-96-8 | 0.869 | 0.822 | 0.914 | 0.926 | 0.882 | 254.0 | +9%, +9%, +15%, +11%, +7% |
| 24-48-100-96-96-4 | 0.865 | 0.822 | 0.918 | 0.921 | 0.881 | 256.5 | +10%, +8%, +11%, +12%, +8% |

**5. The one that ships, again** (`raw/5-final`), beside the same rule without the limit for a `static` function's only call. That one is 2% slower in `radlink`, so the limit stayed:

| | `radlink` | `radbin` | speedtest1 | Lua | Mean |
| --- | ---: | ---: | ---: | ---: | ---: |
| The rule | 0.859 | 0.799 | 0.917 | 0.921 | 0.873 |
| Without that limit | 0.880 | 0.802 | 0.909 | 0.934 | 0.880 |

**6. With `main` as of 12:00 UTC merged in** (`raw/5-final/merged`): `main` at buster's `12ccc1079`, #6267 at `7ea2ce4df`, and small functions on top at `251a1fd17`. M cycles, and as a ratio to #6267:

| | `main` | #6267 | Small functions | | clang -O2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `radlink`, 241 Windows objects | 2,852 | 2,760 | 2,416 | **0.875** | 1,323 |
| `radbin --rdi` | 299 | 286 | 228 | **0.796** | 108 |
| speedtest1 | 1,758 | 1,743 | 1,593 | **0.914** | 1,215 |
| Lua's scripts, geometric mean | 1.000 | 0.990 | 0.913 | **0.922** | 0.654 |
| Mean of the four | 1.000 | 0.976 | 0.855 | **0.876** | 0.525 |
| Sort, 8-byte integers | 395 | 272 | 268 | 0.983 | 231 |
| Sort, 24-byte structures | 332 | 272 | 268 | 0.985 | 201 |

## Compile time before the final code

M cycles of user and kernel, medians, `buster-wf-opt -O2` without and with small functions (`raw/5-final`), before buster#6335 made `main` 14% faster:

| | Without | With | |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 222.2 | 251.0, 249.9 and 249.4 at three placements | +13% |
| `lnk.c` | 297.7 | 310.8 | +4.4% |
| `radbin_main.c` | 170.4 | 180.1 | +5.7% |
| `raddbg_main.c` | 634.0 | 716.8 | +13% |
| Lua | 154.4 | 165.1 | +6.9% |
| `sqlite3.c` at `-O1` | 216.2 | 223.1 | +3.2% |
| `lnk.c` at `-O1` | 294.1 | 297.7 | +1.2% |

**Where `sqlite3.c`'s 29 M go** (`profile/`): 11.8 M are the inliner, of which 4.5 M copy bodies; 11.1 M are the back end, which has 16% more rows to select and allocate; 3.5 M are B1 and the SSA builder; and the rest is spread over the front end and the kernel.

## The final code

**Run time** (`raw/6-final/run`): the programs were built at buster#6350's `0270139dd`, and `ce300e63e` makes the same objects for them, byte for byte. `main` is at `b240baccc`. User cycles in M, mean of two placements:

| | `main` | #6350 | | clang -O2 |
| --- | ---: | ---: | ---: | ---: |
| `radlink`, 241 Windows objects | 2,727 | 2,380 | **-12.7%** | 1,322 |
| `radbin --rdi` | 276 | 226 | **-18.0%** | 108 |
| speedtest1 | 1,769 | 1,596 | **-9.8%** | 1,211 |
| Lua's five scripts, together | 1,400 | 1,301 | **-7.1%** | 901 |

`.text` grows by 6.2% for `lnk.c`, 7.1% for `radbin_main.c`, 13.5% for `raddbg_main.c`, 8.8% for `sqlite3.c` and 4.7% for Lua.

**Compile time** (`raw/6-final/compile`, arm `f38`, which is `ce300e63e`, over `m37`, which is `main` at `717997137`). User and kernel cycles in M. At `-O2` it's the mean of two placements, and of four for `sqlite3.c`:

| | `main`, `-O2` | #6350 | | `main`, `-O1` | #6350 | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 190.4 | 219.2 | +15.1% | 183.6 | 191.5 | +4.3% |
| `raddbg_main.c` | 560.3 | 639.9 | +14.2% | 534.4 | 552.9 | +3.5% |
| Lua | 141.8 | 153.1 | +8.0% | 141.3 | 146.7 | +3.9% |
| `radbin_main.c` | 154.2 | 166.0 | +7.7% | 151.9 | 154.6 | +1.8% |
| `lnk.c` | 265.3 | 285.3 | +7.5% | 260.9 | 264.4 | +1.3% |

**Where `lnk.c`'s 20 M go** (`profile/lnk`): 8.2 M are the inliner, 10.2 M the back end, which writes 6% more code, and 1.5 M the SSA builder.

**A trap on the way:** buster#6335 has each function read once, and only a few checked by `-O0`'s reader as well. With small functions inlined, `lnk.c` lost most of that at first (+15.7%): what those few refer to looked as if only `-O0`'s code did, so 1,333 functions were
checked too early. `ce300e63e` checks them last, and 10 are left. The objects are the same.

**Random programs, none wrong:** 440 of Csmith's and 150 of YARPGen's at the limits that ship, 113 with every function `always_inline`, and 506 on ten builds with tiny limits (`scripts/stress.py`, `rnd-stress.sh`), which reach the refusals and the full tables. 28 more
were refused with a message.

## Tried and left out

- **Large functions with one call** (up to 4,000 rows): 1.5% faster in round 2 and 0.3% in round 3, for 25 and 15 M cycles more in `sqlite3.c`.
- **Call frequencies estimated from the call graph:** the fifth of the calls that they rank highest has 18% of SQLite's calls at run time, 1% of Lua's and 32% of `radlink`'s. That's no better than chance.
- **Two savings in the compiler that saved nothing** (`raw/6-final/left-out`, arms `g4` and `g5`): places of an aggregate's parts computed instead of looked up, and whole vectors of rows in `wf_b2_soa_dce_homes_fixpoint`. `sqlite3.c` stayed within 0.6%, which is the noise.
- **Other weights** for loads, stores and branches, or fewer rows for arguments that are constants: no difference that a rule could use.
- **Objects that wait until no value refers to them** before another body takes them: 12.8 KB more code in `raddbg`, for nothing. An aggregate is a value in the IR, so it can't change.

## Method

`scripts/hold.sh` runs one comparison in one hold of the 9700X's lock, on CPU 2, with a fresh copy of each program and the arms in rotated order. `scripts/rules.sh` and `armset.sh` build a compiler and the four programs for each rule, `med5.py`, `sum5.py` and `sumc.py` make the
tables. In `raw/`, arm `z` is without small functions and `c` is clang 23.1.8; `raw/arms.txt` has the rules of the others. All arms of a program print the same or write the same files.
