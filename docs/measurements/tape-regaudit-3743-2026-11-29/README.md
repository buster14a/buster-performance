# The tape generator's register bookkeeping, audited (buster#3743)

On 2026-11-29 the owner asked about a leak reported on
[buster#3743](https://github.com/buster14a/buster/issues/3743#issuecomment-7262663022): the tape generator leaves a
temporary's register taken after a conditional whose second arm divides. The generator session fixed that leak in
[buster#3755](https://github.com/buster14a/buster/pull/3755). This session was asked for the other half: whether any
shape does the opposite, marking a register free while a value still lives in it. That would be a miscompile, not a
leak. [The claim](https://github.com/buster14a/buster/issues/3743#issuecomment-7263186990) and
[the result](https://github.com/buster14a/buster/issues/3743#issuecomment-7263524706) are on the issue. The fix
for what it found is [buster#3757](https://github.com/buster14a/buster/pull/3757).

## What was found

- **The leak** is one shape on every corpus: a conditional whose second arm divides. That is four statements of
  `sqlite3.c` and two of `test-tape`'s programs, and nothing else in `tests/**/*.c` or c-testsuite. #3755 removes it;
  with #3755 the checks below find nothing on the corpus.
- **A miscompile of the opposite kind**, in `tape_cc_binary_pointer`, `p - q` whose element size is not a power of
  two. The released right operand stays on top of the value stack with its old registers. The division's two
  evictions then scan it. One moves a live value into the operand's old base, and the "spill" of the stale operand
  overwrites it there with `lea X,[X+rdx*s]` (`cases/ptrdiff.c`'s `f5`; `results/ptrdiff.tape.dis`). No corpus unit
  reaches it. 53 of 850 random programs do on `main` (all 13 of the crashes) and 23 of 850 on #3755, which doesn't
  touch it. buster#3757 makes the operand no value once released. That changes none of the corpus's 2,490 objects
  (`results/bytes-pr.log`).
- **Not register bookkeeping:** 57 of the 850 still differ from clang with both fixes and every check silent. They
  are UBSan-clean. The reduced shape (`cases/r154.c`) is a 32-bit unsigned conditional stored to a `long`, which
  keeps a call's upper half: tape -2999996, clang 4291967300. Not fixed here.

## How

All runs were on `benchpress` (Ryzen 7 9700X), each under `~/buster-fast-bench/exclusive.sh` by itself
(`scripts/lock.sh`). Nothing here is a timing.

- **The checks** (`checks.patch`, against buster `1361ad60`) are compiled into the tape unit under
  `BUSTER_TAPE_DEBUG_REGISTERS`, like the path's other `BUSTER_TAPE_DEBUG_*` hooks; the product is unchanged.
  - After every operator, every temporary is either free or held by exactly one value of the expression. A report
    is "free but held", "held twice" or "lost after an operator".
  - At a statement's start, nothing of an expression is left and every register is free.
  - `tape_cc_gp_evict` may not find two holders of the evicted register.
  - `tape_cc_spill_value` may not spill a value whose registers are already marked free.
  - A register handed out may not be held by a value. This one also counts slots that a handler has raised `vtop`
    over before writing them (`tape_cc_incdec`'s `old` and `sum`), so it reports false positives; its sites are
    in `results/sites.txt`.

  `REGAUDIT_NO_RESET` keeps the free sets as the product leaves them at a statement's start; without it they are
  reset after a report, so that each leaking statement is counted on its own. The patch also has two audit-only
  defines, used only to attribute the random programs' failures: `REGAUDIT_FIX_LEAK` (a release at the conditional's
  join; not #3755's fix) and `REGAUDIT_FIX_STALE` (buster#3757's line).
- **The harness** `regaudit.c` includes `c_tape.c` and builds the driver's request for `-c` from `--predefines`,
  `-isystem`, `-I` and `-D`, as the earlier records' `tape_main.c` does, with
  [`tape-path-3743-2026-11-29/scripts/features.txt`](../tape-path-3743-2026-11-29/scripts/features.txt) (the same bytes). `-DREGAUDIT_PLAIN`
  builds it without the checks: the product's generator. `scripts/mk.sh NAME SRC [flags]` builds `bin/regaudit-NAME`
  with the 9700X job's clang 23.1.4.
- **The builds:**

  | name | sources | defines |
  | --- | --- | --- |
  | `plain-main` | buster `1361ad60` | `REGAUDIT_PLAIN` |
  | `main-audit` | `1361ad60` + `checks.patch` | |
  | `main-o0` | the same, `-O0 -no-pie` | (for `addr2line` of the sites) |
  | `fix-leak`, `fix-stale`, `fix-both` | `1361ad60` + `checks.patch` | `REGAUDIT_PLAIN` and the fix defines |
  | `audit-both` | `1361ad60` + `checks.patch` | both fix defines |
  | `pr-plain`, `pr-stale` | #3755 `8ccf1012` + `checks.patch` without its `REGAUDIT_FIX_LEAK` hunks | `REGAUDIT_PLAIN` (and `REGAUDIT_FIX_STALE`) |
  | `pr-audit`, `pr-audit-stale` | the same | (and `REGAUDIT_FIX_STALE`) |
  | `tree-fix`, `tree-nofix` | buster `3c81242b` + buster#3757, and without its line | `REGAUDIT_PLAIN` |

- **The corpus** (`scripts/corpus.sh`): the frozen `sqlite3.c` and `shell.c` with the 9700X job's options, `test-tape`,
  the repository's `tests/**/*.c` (4,951 files, 2,064 objects written) and c-testsuite `5c727565` (220 files, 424
  objects), each for PIC and without. Logs: `results/main-*.log` and `results/pr-*.log` (`REGAUDIT_NO_RESET`),
  `results/sqlite-main.log` and `results/tape-main.log` (reset).
- **The random programs** (`regfuzz.c`, `regfuzz SEED 40 CASE`): 40 functions a seed, each up to four statements of
  deep right-nested expressions. The operands are parameters, records and arrays. The operators include
  conditionals, divisions and remainders by 1 to 8, masked shifts through `unsigned long`, pointer differences of a
  12-byte record through indexed loads, calls, casts, comparisons, and postfix updates at statement level. A driver
  calls each function with two sets of arguments. The tape path's object and clang 23.1.4 `-O0 -fwrapv`'s are linked
  with the same driver and their outputs compared (`scripts/fuzz.sh`, `scripts/variants.sh`,
  `scripts/variants-pr.sh`). Every seed that still differed with both fixes was built again by clang under
  `-fsanitize=undefined` (`scripts/ubsan.sh`) and ran clean, with the same output (`results/ubsan-*.log`).

  | seeds | `main` | + leak release | + `b` cleared | both |
  | --- | ---: | ---: | ---: | ---: |
  | 1 to 250 (`results/variants-1.log`) | 25 differ, 2 crash | 17, 0 | 12, 0 | 12, 0 |
  | 251 to 850 (`results/variants-251.log`) | 71, 11 | 55, 4 | 42, 0 | 42, 0 |

  | seeds 1 to 850 (`results/variants-pr.log`) | #3755 | #3755 + `b` cleared |
  | --- | ---: | ---: |
  | differ from clang | 73 | 57 |
  | crash | 7 | 0 |
  | register findings (`pr-audit-stale`, `REGAUDIT_NO_RESET`) | | 0 |

- **The fix's checks** (`scripts/check.sh`, `results/check.log`): buster `3c81242b` with buster#3757 built for Release.
  The self-parse and the `-Wall -Werror` self-check of `main.c` both had status 0. `test-call-graph` had 0 failures
  and `check-call-graph` 0 cycles. `test-tape` ran 45 programs. `f5` through `build/compiler -c --tape` gave clang's
  results. `scripts/expect.sh stale` gave the new `test-tape` program's result from clang at `-O0` and `-O2 -fwrapv`,
  each also under UBSan (`results/directed.log`). `scripts/bytes.sh pr-plain pr-stale` compared every corpus object.
