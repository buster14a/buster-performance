# The base's modules (buster#6269, Mod 3b)

December 28, 2026, in a container with 4 CPUs, with the pinned clang and libclang 23.1.4. The head is buster `006e8a606`, which contains `main` at
`5f6794715`. The open pull requests and the planted faults were tried on `bf4027516`, two commits before it: these change `#include` lines, the table's
language mode and the tool's exceptions.

**The question:** the base's six files are taken apart into modules. Is every definition still there, do the programs that ship have the same code, and
does each new check refuse the mistake that it is for?

| | |
| --- | --- |
| Definitions, on the commit that makes the modules build, tests included (`account.txt`) | 5,864 over 26 builds, each there again once, where the list says, with its text byte for byte |
| Definitions, on the head, the modules alone (`account.txt`) | 5,461 over 26 builds, the same result. 53 more had been in `buster-wf`, for its test of the CPU's selection alone, and are in that test's own program now (`given-up.txt`). The list names each of them, and the account fails if one is missing there or is still in the program. The tests have their framework around them by then, so they are in the first account only |
| Code of the five programs that ship, against `main` (`same-code.txt`) | The same, by `same-code --strict`. `buster-cc`, `buster-opt`, `buster-cxx` and `buster-ldc` are the same files. `buster-ld` has the same functions at the same addresses, and its own file differs because `assert` prints file names. No function of any of them is at another address |
| The 25 open pull requests of that hour (`open-pull-requests.txt`) | 20 give the same tree whether `restructure merge` brings them over the move, or they merge with `main` first and are moved then. The other five have a conflict with `main` itself, and over the move they have the same one, in the same file |
| Mistakes planted in the tree (`faults.txt`) | Each of the nine is refused by its own check, with the place |
| Mistakes planted in `module-tests` (`mutations.txt`) | Its self-test finds all 12 |

**No program is timed,** because none of the five has a function that changed or moved.

**ThreadSanitizer** stops `test-executable` and `test-foreign-corpus` with three reports, all in `executable_reduce_got`. `main` has the same three:
that is buster#6628.

## Newer C libraries

The first head built with the container's glibc 2.39 and in CI's builds, but not on the 9700X (2.44 as Arch Linux ships it): `assert.h` has no guard
around its declarations there, and `arena.c` and `lane.c` included it a second time behind the pragma for internal linkage. And the static analyzer's
job (2.43) couldn't parse `buster-cc`, because `modules.txt` asked for C23, where that glibc makes macros of four functions that `buster-cc` defines.
Since `af158db0e` both are fixed. All programs and units, their sanitizer builds and `modules check` were tried with the headers of 2.39, of
Ubuntu's `libc6-dev` 2.43-2ubuntu2.9 and 2.44-1ubuntu3, and of the last one with the 9700X's `assert.h`.

## Files

- `account.sh BUSTER HEAD MODULES RESTRUCTURE` makes both accounts, about 40 s.
- `given-up.txt` are clang's rows, of the tree before the move, for the 53 definitions of `src/buster/cpu.h` in `buster-wf`.
- `open.sh BUSTER HEAD MAIN N...` tries pull requests, about 2 s each.
- `faults.sh BUSTER HEAD MODULES MODULE-TESTS RESTRUCTURE ISA-TEST` plants the mistakes in the tree, about 100 s.
- `mutate-module-tests.py`, in a checkout with clang on `PATH`, plants those in the tool, about 35 s.
- `same-code.txt` is what `build/same-code --strict revisions build/same 5f6794715 006e8a606` printed.
