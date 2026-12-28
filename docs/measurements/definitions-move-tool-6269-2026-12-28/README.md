# The tool that moves definitions (buster#6269, Mod 3a)

December 28, 2026, in a container with 4 CPUs, with the pinned clang and libclang 23.1.4. The base is buster `87f7c0909`, and the tool that
of buster#6651, after its first review. Nothing here is a timing.

**The question:** does `restructure` take the base's files apart as the list `restructure.names` says, without losing a definition, and does
an open branch come over that move with everything that it has changed?

| | |
| --- | --- |
| Definitions, over 26 builds (`account.txt`) | 5,514, each there again once, where the list says, with its text byte for byte. The units of `build/compiler` share 17 variables, and 19 with ASan, each with one owner. The tool's cut and clang agree about every piece, before and after |
| The 26 open pull requests of that hour (`open-pull-requests.txt`) | 23 give the same tree whether they come over the move, or merge with the base first and are moved then. #6525, #6569 and #6583 have conflicts with `main` itself |
| The 113 commits that had changed `lane.c` (`replay.txt`) | Each version before and after was moved. Of 6,477 changed lines none is lost. 109 commits have exactly the same changed lines, but for declarations that the move makes and text that it drops. In the other four `diff` pairs braces or repeated lines in another way. In 48 commits something changes that has no place after the move, and there `merge` stops and says so |
| 29 mistakes planted in the tool (`mutations.txt`) | Its self-test finds all of them |

**What the first review found:** the account compared a definition's words, so another blank in a string was the same to it, and it passed over a
lost `static` in any line. It compares bytes now. These four mistakes are new in `mutate.py`: a lost `static` of a function, a kept one of a declared
function, one that goes from a function's body, and an `#include <tests/...>` that stays.

**The edits by hand** in the trial are `hand.py`'s: `base_unity.c`, the thread report and the start page's macro in `main.c`, the test switch
that becomes two, and the pragmas around `cpu.c` and `os.h`. Mod 3b makes them properly.

## Files

- `trial.sh BUSTER MODULES` makes the trial and the account, in about 15 s.
- `open.sh BUSTER N...` tries pull requests, about 3 s each.
- `replay.py REPO TOOL NAMES` moves each commit's `lane.c`, about 8 s.
- `mutate.py CLANG`, in a checkout, plants the mistakes, about 45 s.
