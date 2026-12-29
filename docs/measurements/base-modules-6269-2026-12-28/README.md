# The base's modules (buster#6269, Mod 3b)

December 28, 2026, in a container with 4 CPUs, with the pinned clang and libclang 23.1.4. The head is buster `653676038`, which contains `main` at
`6eced83f3`. The mistakes in `faults.txt` were planted on `bf4027516`. The changes of source since then are `#include` lines, the table's language mode,
the tool's exceptions and Develop's `--deal`. `account.txt`, `same-code.txt`, `open-pull-requests.txt` and `faults-merge.txt` are of the later head `bf1a1f10a`,
which contains `main` at `46d2a75af`.

**The question:** the base's six files are taken apart into modules. Is every definition still there, do the programs that ship have the same code, and
does each new check refuse the mistake that it is for?

| | |
| --- | --- |
| The move, made again on that `main` with 3b's later commits put on top one by one (`account.txt`) | Exactly the head's files, so no merge has added or lost anything. One line of `src/tests/tools/ci/hosted-offline.c` and one of `src/buster/compiler/engine.h` had to be resolved by hand in merges |
| Definitions, on the commit that makes the modules build, tests included (`account.txt`) | 5,873 over 26 builds, each there again once, where the list says, with its text byte for byte |
| Definitions, on the head, the modules alone (`account.txt`) | 5,470 over 26 builds, the same result. 53 more had been in `buster-wf`, for its test of the CPU's selection alone, and are in that test's own program now (`given-up.txt`). The list names each of them, and the account fails if one is missing there or is still in the program. The tests have their framework around them by then, so they are in the first account only |
| Code of the five programs that ship, against `main` (`same-code.txt`) | The same, by `same-code --strict`. `buster-cc`, `buster-opt`, `buster-cxx` and `buster-ldc` are the same files. `buster-ld` has the same functions at the same addresses, and its own file differs because `assert` prints file names. No function of any of them is at another address |
| The 55 other open pull requests of 03:45 UTC on December 29 (`open-pull-requests.txt`) | 42 give the same tree whether `restructure merge` brings them over the move, or they merge with `main` first and are moved then. Nine conflict with `main` itself, and over the move they have the same conflicts, text by text. Four conflict with 3b's own edits, not with the move: #6776, #6828 and #6831 add a test to `src/tests/compiler/driver.c` beside `wf_test_host_tier`, which stands in `src/tests/cpu.c` now, and #6826 adds a function to `unit.c` beside a new `#include` |
| Mistakes planted in the tree (`faults.txt`) | Each of the nine is refused by its own check, with the place |
| Mistakes planted in `module-tests` (`mutations.txt`) | Its self-test finds all 12 |
| Mistakes planted for `account.sh` and `open.sh` (`faults-merge.txt`) | All seven are found: a function that the merge or a later commit has lost, a parent that the head hasn't merged, a merge that resolved by hand what the tool moves, and one conflict more in a branch that merges with `main` and in one that doesn't |

**No program is timed,** because none of the five has a function that changed or moved.

**ThreadSanitizer** stops `test-executable` and `test-foreign-corpus` with three reports, all in `executable_reduce_got`. `main` has the same three:
that is buster#6628.

## Build times

**The first comparison** (`times-1`, `006e8a606` against `5f6794715`, on the 9700X) found one build of six slower than the limit of 1%, and I ended it after five
rounds: after an edit of the linker's `import.c`, Develop took 1.4% to 2.1% more CPU time. Its wall time was the same.

**The cause:** Develop deals the optimizer's work into eight parts of each unit by a hash of each file's path. `lane.c` had become three files, and
`arena.c` came into parts that an edit of `import.c` rebuilds. The eight parts cost 292,557 instead of 282,751 by the splitter's estimate.

**The first fix was wrong.** `e7d40bee3` took another number for `--deal`, 475512, which is mixed into that hash. By the splitter's estimate it made the edit
of `import.c` cost 263,224 instead of `main`'s 282,751. The second comparison (`times-2`, `6183de1e2` against `394bde3ce`, five rounds) says otherwise:

| | Wall time | CPU time |
| --- | ---: | ---: |
| The edit beside the arena's declarations | 4.49 → 1.80 s, −60.0% | 24.6 → 5.3 s, −78.5% |
| The edit of `import.c` | 3.84 → 3.86 s, +0.6% (+0.4 to +0.8) | 11.5 → 12.4 s, **+7.6%** (+7.4 to +7.8) |

**The estimate counts what costs nothing.** `presplit --report` gives a function its size, a test's too. But Develop leaves the tests unoptimized. `main`'s part 0,
which this edit rebuilds, has an estimate of 59,867, mostly tests, and takes 0.8 s. Parts of that size without tests take 2 to 2.6 s. I had compared only
estimates with each other, and never one with a real compile.

**The second choice** (`deal/choose.py`, `deal/choice-2/`):

1. The CPU time of all 320 parts of ten numbers (`allparts.py`, `parts.txt`), fitted on five numbers and tried on the other five: 0.45 s for each 10,000 of optimized
   functions, 0.06 for tests, 0.43 for bodies read from other parts. On the five others that explains 97% of the variance, and the plain estimate 73%. So a
   test's function counts for 0.163 of an optimized one. The bodies from other parts aren't in the calculation, which is why step 4 is needed.
2. Conditions, on this tree (`614ae0361` against `13b6f941e`) and on the noon tree of the first choice (`3cafc8309` against `2dda9f472`): no unit's largest part is larger
   than `main`'s, and the timed edit of `import.c` costs at least 3% less than on `main` and rebuilds no larger part. The other timed edit costs 0.
3. Of the first million numbers 120 pass on the one tree, 69 on the other and 36 on both (`numbers.txt`). 644689 has the lowest average over an edit in each file.
4. Real compiles of the parts that the edit of `import.c` rebuilds, in turn with `main`'s:

| | `main` | 3b with 90 | 3b with 475512 | 3b with 644689 |
| --- | ---: | ---: | ---: | ---: |
| An edit in each file, on average, by the new measure | | 128,899 | 116,037 | 112,898 |
| The timed edit of `import.c`, by the new measure | 203,079 | 213,377 | 216,090 | 162,803 |
| Its CPU time against `main`'s, today's tree (`pairs-now.txt`) | | | +13.6% | −16.1%, standard error 4.6 |
| The same on the noon tree (`pairs-noon.txt`) | | | | −16.5%, standard error 1.3 |

- These are the optimizer's parts alone, a little more than half of the build's CPU time.
- Not every number that looks good by calculation is good: of the 36, measured one after another (`cpu-now.txt`), four took 9.2 to 9.7 s, and `main` 8.1 to 10.0 s
  in between.
- `deal.py`'s real splits agree with the calculated ones in all 93 edits at three numbers.

**The final comparison** comes after the review of `bf1a1f10a`, in two halves, because each merge of a compiler change makes four of the six builds stale and
leaves the two of the linker's side alone:

| Build (`times-3a`, `bf1a1f10a` against `46d2a75af`, five rounds) | Wall time | CPU time |
| --- | ---: | ---: |
| The edit beside the arena's declarations | 4.48 → 1.77 s, −60.6% | 24.3 → 5.3 s, −78.4% |
| The edit of `import.c` | 3.84 → 3.82 s, −0.5% (−1.0 to +0.1) | 11.5 → 10.5 s, **−9.2%** (−9.3 to −9.1) |

`candidate.sh` then says for each of the six builds whether its times still hold when `main` has moved on. Each side is compared with its own timed revision, and
what isn't the same is stale. Since December 29 one thing more is allowed, which David approved: `main` got a change of the C compiler about every 20 minutes, and by the
old rule each one made four of the six builds stale. For the C compiler's own three programs another text is no harm if both sides still make the same objects from it, as in
the timed pair, and differ in the same lines that they read. With `7d8c54e7a` and 3b on it the three objects are the same, clean and after both edits, and 36 lines
of 151,979 to 216,822 differ. `faults-candidate.txt` has what the script says about twelve changes.

## Newer C libraries

The first head built with the container's glibc 2.39 and in CI's builds, but not on the 9700X (2.44 as Arch Linux ships it): `assert.h` has no guard
around its declarations there, and `arena.c` and `lane.c` included it a second time behind the pragma for internal linkage. And the static analyzer's
job (2.43) couldn't parse `buster-cc`, because `modules.txt` asked for C23, where that glibc makes macros of four functions that `buster-cc` defines.
Since `af158db0e` both are fixed. All programs and units, their sanitizer builds and `modules check` were tried with the headers of 2.39, of
Ubuntu's `libc6-dev` 2.43-2ubuntu2.9 and 2.44-1ubuntu3, and of the last one with the 9700X's `assert.h`.

## Files

- `account.sh BUSTER PARENT HEAD MODULES RESTRUCTURE` makes the move again on `PARENT` and both accounts, about 40 s.
- `given-up.txt` are clang's rows, of the tree before the move, for the 53 definitions of `src/buster/cpu.h` in `buster-wf`.
- `open.sh BUSTER HEAD MAIN N...` tries pull requests, about 1 s each. Until 23:36 UTC on December 28 it couldn't merge a file that a branch and 3b's
  later commits both change, and called such a branch *different* (#6689, whose files are the same). A conflict with 3b's own edits, the same both ways,
  has a line of its own now, and still fails.
- `faults-merge.sh BUSTER PARENT HEAD MODULES RESTRUCTURE CLEAN CONFLICTING` plants mistakes for these two, about two minutes.
- `candidate.sh BUSTER TIMED-BASE TIMED-HEAD PARENT CANDIDATE [TIMES]` judges build times, about two minutes for each commit.
- `faults-candidate.sh BUSTER BASE HEAD` plants changes for it, about 50 minutes, or some by `CASES`.
- `deal/`: `scan.py`, `edits.py` and `deal.py` make real splits, `model.py` calculates them. `dump.py` makes the splitter that writes `model.py`'s data.
  `choose.py` is `model.py` with the measure that is right, for more than one tree. `parttime.py` and `allparts.py` compile parts and take their CPU time, `pairs.sh` in turn
  with `main`'s. `model.txt`, `main-90.txt`, `edits-15-numbers.txt` and `scan.txt.xz` are of the first choice.
- `times-1/` has the first comparison's samples, and its table by round means.
- `faults.sh BUSTER HEAD MODULES MODULE-TESTS RESTRUCTURE ISA-TEST` plants the mistakes in the tree, about 100 s.
- `mutate-module-tests.py`, in a checkout with clang on `PATH`, plants those in the tool, about 35 s.
- `same-code.txt` is what `build/same-code --strict revisions build/same 6eced83f3 653676038` printed.
