# Two ways to inline a call in buster-wf-opt: which one ships (buster#6090)

2026-12-23, Ryzen 7 9700X. **B, the copy, ships.** It compiles in 9.4% fewer cycles than A over the six rows, its programs run no slower, and it needs less
memory. The rules below were pushed before the first timing (commit `69e1b9dd10`), and are unchanged.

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

## How it was run

- **The code** is `both-methods.patch`: both methods behind `BUSTER_WF_INL_METHOD` and `BUSTER_WF_INL_SETTING`. It applies to buster#6103's head `1a9bbb76a` merged into
  `main` at `9dd989d2e`, with the conflict solved as [the comment on buster#6166](https://github.com/buster14a/buster/pull/6166#issuecomment-8001201398) says, and buster `31e579b82` on top.
  A is `c_wavefront_opt_inline_again.c`, B `c_wavefront_opt_inline_copy.c`.
- **Builds:** `scripts/build-arms.sh` in a cloud container (clang 23.1.8), for the Zen 5 host target, with 0, 528 and 1,056 bytes of padding. `scripts/build-progs.sh` builds speedtest1
  (SQLite 3.53.2) and Lua 5.4.8 with each.
- **Runs:** `scripts/queue2.sh` with `plan-ab2`: 13 holds of the host's lock, 13 to 49 seconds each. `scripts/hold.sh` runs the arms in turn, 25 rounds and a warm-up, every second round
  backwards, each arm from a fresh copy of its executable, on CPU 2 under `perf stat`.
- **Arms:** `a1` and `b1` are A and B at setting 1, `a2` and `b2` at setting 2, `c1` and `c2` second copies of B's files, `n0` the same tree without an inliner, `m0` `main` at `9dd989d2e`.
- `scripts/med2.py raw/*.txt` makes `tables.txt`. Each file in `raw/` has the SHA-256 of its executables, the kernel and the load, and a line for each run: arm, round, exit status, cycles
  (user, kernel), instructions (user, kernel), mispredicts.
