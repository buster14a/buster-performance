# The base's modules (buster#6269, Mod 3b)

December 28, 2026, in a container with 4 CPUs, with the pinned clang and libclang 23.1.4. The head is buster `653676038`, which contains `main` at
`6eced83f3`. The mistakes in `faults.txt` were planted on `bf4027516`. The changes of source since then are `#include` lines, the table's language mode,
the tool's exceptions and Develop's `--deal`. `account.txt` and `faults-merge.txt` are of the later head `a97b3aa95`, which contains `main` at `56ac2836f`.

**The question:** the base's six files are taken apart into modules. Is every definition still there, do the programs that ship have the same code, and
does each new check refuse the mistake that it is for?

| | |
| --- | --- |
| The move, made again on that `main` with 3b's later commits put on top one by one (`account.txt`) | Exactly the head's files, so no merge has added or lost anything. One line, of `src/tests/tools/ci/hosted-offline.c`, had to be resolved by hand in two merges |
| Definitions, on the commit that makes the modules build, tests included (`account.txt`) | 5,873 over 26 builds, each there again once, where the list says, with its text byte for byte |
| Definitions, on the head, the modules alone (`account.txt`) | 5,470 over 26 builds, the same result. 53 more had been in `buster-wf`, for its test of the CPU's selection alone, and are in that test's own program now (`given-up.txt`). The list names each of them, and the account fails if one is missing there or is still in the program. The tests have their framework around them by then, so they are in the first account only |
| Code of the five programs that ship, against `main` (`same-code.txt`) | The same, by `same-code --strict`. `buster-cc`, `buster-opt`, `buster-cxx` and `buster-ldc` are the same files. `buster-ld` has the same functions at the same addresses, and its own file differs because `assert` prints file names. No function of any of them is at another address |
| The 33 other open pull requests of that hour (`open-pull-requests.txt`) | 29 give the same tree whether `restructure merge` brings them over the move, or they merge with `main` first and are moved then. #6569, #6586 and #6672 conflict with `main` itself, and over the move they have the same conflicts, text by text. #6668 has a conflict of its own with 3b, not with the move: it changes a line of a shell script between two that 3b changes |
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

**The fix** (`e7d40bee3`) is another number for `--deal`, which is mixed into that hash. It was chosen by calculation (`deal/`):

1. In no unit the largest part may be larger than before the move, and the edit of `import.c` that is timed may cost no more than there
   and rebuild no larger part (82,711).
2. For the rest an edit is made in each file of the base and the linker, a statement on a line of its own in the file's middle function, and what
   counts is the cost of the parts whose bitcode changes, over all files, weighted by their lines.

| | `main` | 3b with 90, the old number | 3b with 475512 |
| --- | ---: | ---: | ---: |
| The edit of `import.c` that is timed | 282,751 | 292,557 | 263,224 |
| The edit beside the arena's declarations that is timed | 749,102 | 0 | 0 |
| An edit in each file, on average | 200,728 | 182,291 | 149,102 |
| The largest part of any unit | 109,057 | 109,057 | 91,662 |

- Of the first 720 numbers, tried with real splits, 14 pass the first half of rule 1, and none all of its second half: with 579 the
  edit of `import.c` rebuilds only 247,667, but its largest part is 100,000. So `model.py` calculates the splits of more numbers from the splitter's own data. It agrees with all 465 real edits at 15 numbers and with 2,880 real splits. 841 of the first million numbers pass rule 1.
- 475512 has the lowest average of those, and real splits gave the figures above. With the functions at 10%, 25%, 75% or 90% of each file it is also
  better than 90.

**The final comparison** comes after the review, on the head that is to be merged. `candidate.sh` then says for each of the six builds whether its times still hold when
`main` has moved on. `faults-candidate.txt` has what it says about nine changes, among them one that both sides share and that only one side's edit
optimizes again.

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
- `candidate.sh BUSTER TIMED-BASE TIMED-HEAD PARENT CANDIDATE [TIMES]` judges build times, about 40 s for each commit.
- `faults-candidate.sh BUSTER BASE HEAD` plants changes for it, about 15 minutes.
- `deal/`: `scan.py`, `edits.py` and `deal.py` make real splits, `model.py` calculates them. `dump.py` makes the splitter that writes `model.py`'s data.
- `times-1/` has the first comparison's samples, and its table by round means.
- `faults.sh BUSTER HEAD MODULES MODULE-TESTS RESTRUCTURE ISA-TEST` plants the mistakes in the tree, about 100 s.
- `mutate-module-tests.py`, in a checkout with clang on `PATH`, plants those in the tool, about 35 s.
- `same-code.txt` is what `build/same-code --strict revisions build/same 6eced83f3 653676038` printed.
