# One type table and one function for each rule about types (buster#6202, T1), 2026-12-24 and 25

What [buster#6409](https://github.com/buster14a/buster/pull/6409) was checked with, what it costs, and what was tried against that
cost. `main` moved while it was open: each file says which commits it compares.

## Compile time

**`sweep-c838d87-cc/` and `sweep-c838d87-opt/`** are the sweeps that count: `c838d8760` over its base `597acf929`, both drivers, eight corpora
at eight placements. All sixteen means are under 1% (1.0023 to 1.0075 for `buster-wf-cc`, 1.0011 to 1.0062 for `buster-wf-opt -O2`). Three
of the 128 cells are over it when timed again: musl 1.0130 and lnk 1.0124 with `buster-wf-cc`, c-testsuite 1.0104 with `buster-wf-opt`, where
`main`'s own copies differ by 2.75%. Behind that commit only one instruction of `wf_lower_tile` changed (`a61320f10`).

- **`earlier-tables/`:** the results of earlier heads. `7dcb989` is the first with the short paths, `trial-over-c1` had buster#6424 and
  buster#6409 on one tree, and `98b8c60` was stopped during its repeats, its `-O2` one after three placements, since the head changed.
- **`sweep-771ec7e-cc/`, `sweep-771ec7e-opt/`:** complete, before C1 and the short paths: `buster-wf-cc`'s means are 1.0035 to 1.0090.
- **`sweep-9ab771f/`:** the complete `buster-wf-cc` sweep of an earlier head, over the gate: means of 1.005 (SQLite) to 1.014
  (c-testsuite), up to 1.024 at one placement. It was stopped during its repeats, since the head changed. `ratios.txt` has the table.
- **`first-sweeps/`:** the run logs of four sweeps that were stopped when their heads were superseded.
- **`scripts/pack-sweep.sh`** packs a sweep's directory as it is here, and `scripts/sweep-ratios.sh` prints the ratios of a running one.

## Where the time goes

**`counters/`:** medians of `perf stat` on the 9700X, on four corpora at four placements, with `scripts/arms.py`. `scripts/asum.py FILE ARM`
compares with one arm; `summary.txt` has all of them. Totals are cycles in user and kernel mode.

| File | Arms | Result |
| --- | --- | --- |
| `arms1` | A `main` 5f48901, B head 15afe7c, C and D the same with the warm sections at `main`'s page offsets | the offsets change nothing |
| `arms4` | Z base 6453e1d, K1 b460ecd, K2 66a6cc1, K3 9b469ec, K4 36c29bd | the whole cost comes with K2, the table and the rule functions |
| `arms5` | A `main` eb3a836, B head 768aa7a, E the same with leaner rules, F B without its reader for plain members | the reader gains nothing |
| `arms6` | A, F, and G: E with a reader without branches on the member's shape (`scripts/member2.py`) | nor does this one |
| `arms7` | A `main` 91ddff4, H head 8e21328, O H with the rare rules compiled for size (`scripts/small.py`, `scripts/oz.py`) | nothing, though fewer cache lines of code are touched |
| `arms8` | A `main` 9f10350, H 771ec7e, with c-testsuite and kernel events (`scripts/arms9.py`) | c-testsuite is too noisy for this |
| `arms10` | A `main` 9f10350, C1 alone, and C1 with T1 (`scripts/arms10.py`) | C1 costs -0.03% to +0.27%, both together +0.47% to +0.99% |

**`samples/`:** `perf record` by function, on both sides of 66a6cc1 and for today's `main` against two heads (`scripts/rec4.sh`,
`scripts/dsum.py`; functions with fewer than 4 samples are left out of the archives). `by-function.txt` has the differences with their
size in standard deviations. No function stands out, and those that take over 0.1% of the time got 505 bytes smaller
(`function-sizes-K1-K2.txt`).

**`blocks/`:** exact counts of basic blocks, of builds with `-fprofile-generate`. `buster-wf-cc` leaves by a system call, so
`scripts/blocks-patch-exit.py` has it write its profile first, and it's linked without its own entry point. This named what the samples
didn't: every call was asked first whether its function is `f(void)`, and every struct assignment walked the completeness rule.
Without these two, 771ec7e runs 0.07% (radbin) to 0.53% (musl) more blocks than `main`, and 0.80% more on c-testsuite, more than half
of that in one of its 220 units.

`blocks/c1-t1-both.txt` has the same for C1 (buster#6424) alone and with T1.

**`lines/`:** what does explain it, on musl, SQLite, Lua and c-testsuite. `step3.c` steps through the units of one process and notes the
different 64-byte lines of code that each of them touches; `ulines.py` sums them by function, `ubytes.py` counts bytes instead, which
no layout changes, and `step4.c` with `uins4.py` counts instructions. A unit touches about 1% more lines, spread over 60 functions, and
each one comes from beyond L2 at about 40 cycles. After the short paths for the common types (7dcb9895b) the instructions are level with
`main` for `-O0` on c-testsuite (-0.07%), and +0.15% (c-testsuite) and +0.24% (musl) for `-O2`, so the lines are what is left.

**What didn't predict the time:** instructions per unit from the single-stepper (`scripts/step2.c`), and a first count of the different cache
lines of code, of one unit alone in a process (`scripts/distinct-lines.py`). A build that brought that count from +2.7% to +2.2%, with
simulated fetch misses back at `main`'s level, was as slow as before.

## Correctness

- **`scripts/corpora.sh`, `scripts/same.sh`:** the 1,594 objects of the corpora, compared with `main`'s. None differs. Compile both sides on one UTC day: the three RAD units have `__DATE__`.
- **`programs/`:** the generators of the random programs (`rnd.py` for declarators, `rndd.py` for those with up to 25 levels, `deep.py` for
  programs that use deep pointers), and the small forms that were compared with clang and gcc by hand.
- **`scripts/faults.py`, `scripts/faults.sh`:** 51 faults and the suites that should notice them. 50 are caught. `late_count_kept` changes
  nothing: the counter only makes the engine look for late enums in vain. The two `faults-*.txt` are the last runs of those about
  second declarations. `log_kept_sticky`, `streamed_not_noted`, `streamed_not_again` and `counted_new_noted` got through at first, and
  each led to a test that catches it.
- **`scripts/issues.c`, `scripts/issues-other.c`:** the programs of the issues that it closes.
- **`declarations/`:** 1,068 programs with up to three declarations of one function in every order (`gen.py`, `run.sh`, names in `n.txt`),
  and what each compiler's say. clang and gcc agree on all. `main` (9fceb5b) has 432 wrong at `-O0` and 427 at `-O2`, and 98b8c60 none.
  `special.c` has what the orders leave out. `gen-void.py` does the same for functions without parameters, in one file: of 1,688 `main`
  (597acf9) has 332 wrong, and a61320f 4 at `-O0` and none at `-O2`.
- **`selections/`:** 1,600 forms of `?:` between pointers and null pointer constants (`npc.py`). At `-O0` `main` has 636 wrong and 98b8c60
  none; at `-O2` both have the same 636, which is buster#6148's rest and step O1's.
- **`scripts/faults-rules.py`, `scripts/faults-rules.sh`:** the later faults: in the rules' short paths, in what took C1's stand-ins' places,
  in the null pointer constants and in the prototypes. `faults-rules.txt` has the runs. Of 44, 42 are caught; those that weren't at first
  each led to a test. `null_from_a_pointer` changes nothing, since the constant's facts say the same, and `proto_block_loses_linkage` only
  decides whether a call is expanded.
