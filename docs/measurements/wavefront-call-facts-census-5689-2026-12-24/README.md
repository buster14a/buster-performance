# buster#5689: what the call sites of a unit know about a function

Census for [buster#5689](https://github.com/buster14a/buster/issues/5689): facts that all the call sites of an internal function
share (constants, callbacks, small ranges, addresses that aren't null), and facts about what such functions return. Nothing in the
engine changed and no pass was written. The thresholds were
[on the issue](https://github.com/buster14a/buster/issues/5689#issuecomment-8042508959) before the first count.

## Verdict: no go, for every part

A pass over call sites isn't worth building now, and #6315 is no reason to wait and count again.

| Part | Rows gone in the four large units (go: 0.5% in two of them) | Run time (go: 0.5% in the mean, or 1.5% in `radlink` or `radbin`) | |
| --- | --- | --- | --- |
| constants, with the callbacks that are constant | 0.02% to 0.37% | **0.14% fewer cycles in the mean** (95%: 0.40% fewer to 0.13% more); `radlink` 0.25% more, `radbin` 0.51% fewer | no go |
| small ranges | 0.00% to 0.05% | not timed | no go by the counts |
| addresses that aren't null | 0.00% to 0.11% | not timed | no go by the counts |
| returned facts | 0.00% to 0.02% | not timed | no go by the counts |

The issue's own criterion for closing (constants under 0.5% of the rows on SQLite and `raddbg`, "leave constant arguments to the inliner's cost model") is met as well:
0.02% and 0.12%.

## Counts

Rows of `buster-wf-opt -O2`'s IR that go away because of the facts, at an optimistic fixed point over the whole unit, which is the
most that any pass over call sites can reach with these facts. These are **static counts, not run time**. "In loops" weighs each row by
`10^min(loop depth, 4)`.

| After inlining | `sqlite3.c` | `lnk.c` | `radbin_main.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: | ---: |
| rows | 278,466 | 355,988 | 159,870 | 904,299 |
| constants | 45 (0.02%) | 1,307 (0.37%) | 386 (0.24%) | 1,129 (0.12%) |
| callbacks | 2 (0.00%) | 35 (0.01%) | 0 | 4 (0.00%) |
| addresses of data | 2 (0.00%) | 29 (0.01%) | 7 (0.00%) | 29 (0.00%) |
| small ranges | 0 | 92 (0.03%) | 72 (0.05%) | 244 (0.03%) |
| addresses that aren't null | 6 (0.00%) | 43 (0.01%) | 18 (0.01%) | 973 (0.11%) |
| returned facts | 0 | 83 (0.02%) | 34 (0.02%) | 148 (0.02%) |
| **all together** | **55 (0.02%)** | **1,995 (0.56%)** | **538 (0.34%)** | **2,527 (0.28%)** |
| all together, in loops | 0.00% | 0.01% | 0.00% | 0.01% |
| the same before inlining | 80 (0.03%) | 1,533 (0.47%) | 732 (0.50%) | 3,074 (0.40%) |
| pointer calls that become direct, before and after inlining | 1, 1 | 9, 1 | 5, 0 | 16, 8 |

- **Every part is under 0.5% in all four units.** All parts together pass 0.5% in one unit, `lnk.c`; 356 of its 1,995 rows are two functions
  that no call reaches.
- **Lua and musl:** `lvm.c` has none, all of Lua 10 rows (0.02%), musl's 1,336 units 437 rows (0.37%; before inlining 1,663, 1.44%).
- **A pass without a fixed point** (facts that a call's own rows show) gets 52, 1,560, 421 and 1,516 rows: most of it.
- **Loop weights don't change this.** With a cap of 10 on the weight instead of 10,000, all together is 0.01%, 0.29%, 0.25% and 0.14%.
- **Null tests:** if no pointer parameter of any internal function were ever null, 1.78%, 0.25%, 0.09% and 0.31% of the rows would go (0.12% in loops on
  SQLite). The call sites can prove 6 of SQLite's 4,966 rows: its pointers come from memory and from other calls.
- **Arguments that needn't be passed:** 56 of 24,863, 278 of 20,119, 86 of 9,456 and 356 of 43,233.

What the parameters of internal functions are, after inlining, at the fixed point:

| | `sqlite3.c` | `lnk.c` | `radbin_main.c` | `raddbg_main.c` |
| --- | ---: | ---: | ---: | ---: |
| functions with code | 1,702 | 844 | 288 | 1,492 |
| internal: every call is in the unit | 1,086 | 709 | 272 | 1,186 |
| of these, with one call | 253 | 231 | 89 | 320 |
| their parameters | 3,142 | 2,059 | 744 | 2,833 |
| the same integer, null or floating constant | 19 | 82 | 27 | 94 |
| the same function | 2 | 2 | 0 | 4 |
| the same address of data | 2 | 5 | 2 | 6 |
| 2 to 4 integers or symbols | 127 | 55 | 24 | 81 |
| a range | 98 | 38 | 10 | 52 |
| an address that isn't null | 222 | 142 | 77 | 397 |
| a structure | 5 | 428 | 132 | 663 |
| nothing | 2,667 | 1,307 | 472 | 1,536 |

`tables/` has both bounds for all of these, the results of functions, the comparisons of calls' results, and the same before inlining.

## #6315

[#6315](https://github.com/buster14a/buster/issues/6315) will keep small structures in registers, so a fact inside a structure that is passed can then be seen.
Rows on objects that it would take apart: 676, 46,390, 16,846 and 63,967. The census also follows the constant fields of passed structures by itself:
they add 0, 58, 0 and 10 rows. If every fact about a field that it couldn't trace were as good as the best one, the totals would be
55 (0.02%), 2,155 (0.61%), 560 (0.35%) and 2,640 (0.29%), all parts together. That is above 0.5% in one unit, and a go needs two, so there is no reason to wait for #6315.

## Run time

Ryzen 7 9700X, one core, each hold of the lock under 2 minutes. "Constants" is the same program with the parameters that are constant at every call replaced
by their constants in the source: what a pass for constants and callbacks could reach, without its compile cost.

**The run that decides** (`run/hold2.sh`, `run/table2.py`, `raw/*.h1.txt`, `raw/*.h2.txt`): two holds, four placements of the code (0, 16, 32 and 48 bytes), two fresh files of each
build in each, so 16 files a build. Each of the 8 ratios is the constants' two files to the base's two; the interval is a t interval over the 8.

| | M cycles, base | cycles with the constants | 95% interval | instructions | the base's second files to its first | largest difference among the base's 16 files |
| --- | ---: | ---: | --- | ---: | ---: | ---: |
| `radlink` | 2,403.9 | +0.25% | −0.68% to +1.19% | −0.76% | +0.54% | 3.4% |
| `radbin` | 224.9 | −0.51% | −1.01% to −0.01% | −0.23% | +0.06% | 2.3% |
| speedtest1 | 1,610.8 | −0.28% | −0.48% to −0.08% | 0.00% | +0.12% | 1.7% |
| Lua's five scripts | | 0, the same file | | 0 | | |
| **geometric mean of the four** | | **−0.14%** | −0.40% to +0.13% | | | |

- `radlink` does run 0.76% fewer instructions, but this doesn't show in its cycles. The loop weights had predicted almost nothing here (0.01%). The cycle profile predicts better:
  9.3% of `radlink`'s cycles are in functions that lose a row, and weighing each by the share of its rows that go gives 1.1% (`radbin` 0.13%, speedtest1 0.00%; `run/join.py`).
  Most of it is `rdim_str8_match`, `MemFind_avx512`, `cv_rec_next` and `str8_buffer_write`, each with a flag or a pointer that is always 0.
- Speedtest1 runs the same number of instructions, so its 0.28% is a matter of placement and not of constants.

**The first run was too noisy** (`run/hold.sh`, `run/table.py`, `raw/*.p0.txt`, `raw/*.p16.txt`): two placements, one file of each build and a second copy of the base. The mean of the four
programs was 0.38% fewer cycles against one copy of the base and 0.57% against both, so the choice of the copy decided on which side of 0.5% it was. That is why the run above was made.
It also has clang -O2 without `ipsccp` and `called-value-propagation`:

| | clang -O2, M cycles | a second copy | without the two passes | also without `deadargelim` |
| --- | ---: | ---: | ---: | ---: |
| `radlink` | 1,338.1 | 0.00% | −0.83% | −1.30% |
| `radbin` | 108.5 | −0.12% | +0.26% | +0.46% |
| speedtest1 | 1,211.7 | −0.40% | −0.66% | +0.17% |
| Lua's five scripts | 900.6 | −0.42% | −1.15% | +0.23% |

These have one or two files a build, and files of one build differ by more than that. They show no gain from LLVM's passes, and they don't show a loss either.
An instruction profile of both builds (`run/iprof.sh`) lost more than half of its samples, so nothing here uses it.

## LLVM as a second opinion

Instructions of LLVM's IR at the end of clang's `-O2` pipeline, from one pipeline text that is edited (`llvm/`). LLVM has passes for exactly
these facts, `ipsccp` and `called-value-propagation`, and `deadargelim` drops the parameters that are left without a use.

| | whole `-O2` | without the two passes | also without `deadargelim` |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 250,964 | 251,053 (+0.04%) | 251,087 (+0.05%) |
| `lnk.c` | 216,638 | 216,307 (−0.15%) | 216,350 (−0.13%) |
| `radbin_main.c` | 97,765 | 98,108 (+0.35%) | 98,123 (+0.37%) |
| `raddbg_main.c` | 510,377 | 511,087 (+0.14%) | 511,350 (+0.19%) |

And `ipsccp` behind everything, so after inlining, on the code of the middle column. A scalar cleanup follows it, and the control has that cleanup alone:
0.06%, 0.25%, 0.15% and 0.11% fewer instructions than the control. These are a few tenths of a percent, as in the census.

## Compile cost, estimated

Not measured; no pass exists. The back end takes about 78 M of `sqlite3.c`'s 219.2 M cycles at `-O2` (B2 51.9, K-Emit 16.2, encoder 3.0, columns 6.8)
over 242,000 rows: about 320 cycles a row. So the rows that go save about 0.02 M cycles on `sqlite3.c`, 0.64 M on `lnk.c` (0.2% of its compile),
0.17 M on `radbin_main.c` and 0.8 M on `raddbg_main.c` (0.13%).
A pass needs every caller's rows before it can finish a callee, and keeping all of a unit's rows costs 0.4% to 1.4% of a compile by itself
([the inlining guide](https://github.com/buster14a/buster/blob/main/docs/commands/wavefront-inlining.md)): 0.9 M to 3.1 M on `sqlite3.c`.
A pass is therefore a net loss in compile time in all four units, though well inside the 31 M that the inliner's budget has left.

## Method

- **Inputs:** buster `ce8d26e` (`main`, after #6350); SQLite 3.53.2, Lua 5.4.8, musl from buster's pinned corpus; RAD debugger `5b0d5f6`.
  `census/mkdumps.sh` has every command. `dumps.sha256` has the hashes of the 74 `WFIRBIN1` dumps of SQLite, RAD and Lua, and one hash over musl's. The dumps aren't kept.
  They come from `wf_opt_b1_test` with an `-O2` and a `-fno-inline` option (`census/dump-options.patch`), and `wf_opt_verify` passed each.
- **Functions:** `static`, defined in the unit, address used by calls alone (tables of pointers count as other uses), not variadic, not `used` or weak.
  After inlining, functions that get no code because all their calls took the body are left out.
- **What a fact is worth** (`census/wf_call_facts.c`): each function is evaluated twice in SSA form, without the unit's facts and with them, by sparse conditional
  constant propagation over constants, symbols, sets of up to 4 values, ranges and "not null". A row counts if only the second evaluation finds it
  constant, unreached or unused. So what a compiler folds without the facts isn't credited to them. Each part runs alone, and all of them together.
- **Substitution** (`run/rewrite.py`): in the preprocessed source, each use of a parameter with the same constant at every call is replaced by the constant,
  the callbacks included: in 60 functions of `lnk.c`, 21 of `radbin_main.c` and 14 of `sqlite3.c`. The inliner sees the smaller bodies, so this is more than
  a pass after the inliner would get. Lua has none, so its program would be the same file.

## Checks

- **Planted cases** (`planted/`): 110 checks of facts and rows that I worked out by hand, for each kind of fact and for functions whose address is taken,
  recursion, variadic functions, functions that another unit can call, and unreached callers. None is wrong. 11 faults planted in the counter, one at a time,
  are all found (`planted/faults.sh`).
- **The set of functions** equals the symbols of the compiler's own objects: 1,702, 844, 288 and 1,492 functions, no difference.
- **The facts at run time:** a build in which every function traps if a fact that was substituted is false ran `radlink`, `radbin` and speedtest1: no trap.
- **The programs:** every build writes the same executable, PDB, RDI file and speedtest1 hash as the others.
- **A bug on the way:** `buster-wf-opt` falls back to `-O0` code without a message when it estimates its tables too small
  ([#6396](https://github.com/buster14a/buster/issues/6396)). The preprocessed `lnk.c` and `radbin_main.c` trigger it, so
  the run-time builds use a compiler with larger tables (`run/larger-tables.patch`). It writes an identical `sqlite3.o`.

## What this doesn't show

- **Specialized copies.** A fact has to hold at *every* call. A copy of a function for the calls that share a constant is a different pass
  ([#6293](https://github.com/buster14a/buster/issues/6293) is the inliner's side of it), and nothing here measures it.
- **Facts from memory:** a global or a field that always has one value isn't a call-site fact.
- **What later passes make of a fact.** A row counts only if propagation removes it; a cheaper instruction or a better allocation doesn't count. The substituted programs include that.
- **What #6315 does to the inliner.** Functions with fewer rows may be inlined more often, which changes the counts in both directions.
- **Other programs.** Four large C units, Lua and musl. C++ code, with more small callbacks, can differ.
- **`raddbg`'s run time.** It needs a display, so it has counts only.
- **The scaling fixture** of the issue (100,000 callers of one function) is made by `census/scale.py`. The counter is linear on it up to 10,000 callers (26 ms at 5,000,
  50 ms at 10,000). `buster-wf-opt` can't compile the large ones yet (#6396).

Claimed, thresholds set and run by one agent session, named in the claim comment on #5689.
