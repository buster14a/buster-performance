# G2 for buster#4252's first part: sqlite3.c's plain -c count

[buster#4252](https://github.com/buster14a/buster/issues/4252) (the compiler's own source by the tape path) is held to
G2: the plain `sqlite3.c` compile's user instructions, stated. The bootstrap's constructs are rare in `sqlite3.c`,
so a family that costs it is behind a branch that isn't rare enough.

Host: the Ryzen 7 9700X (`benchpress`), each reading inside one `exclusive.sh` hold, `taskset -c 2`. Corpus:
`/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c` (SHA-256 `0a409f16…5e23d`, checked by
each script), options `-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5
-DSQLITE_ENABLE_RTREE -I$sqlite`. Each number is `measure-compile --runs 3`'s median of user instructions, every
binary read forward and then in reverse order. Compilers: znver5 Release with the zen5 bundle's settings
(`zen5-build.sh`: `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0`), built
in a cloud session and copied; `binaries.sha256` has their hashes.

## Final reading (`g2v3.sh`, `g2v3.log`)

The pull request's merged head against the main it merged, both built fresh:

| build | commit | forward | reverse |
|---|---|---:|---:|
| base | main `e5cd1edc` | 174,749,383 | 174,749,401 |
| head | branch `db745b9a` | 174,779,191 | 174,779,201 |

Head is **+29,808 instructions (+0.017%)**. Each binary's plain `-c` of the same unit was then written by the tape
path (no bail), and the two objects are byte-identical (SHA-256 `c7095a6b…aa1b14e`).

## After merging main `3d3a636b` (`g2v12.sh`, `g2v12.log`)

Main's #4606 (a function's alignment gap filled by one 16-byte store) moved the base, so the pull request merged main
again (`a63d2964`: #4606's store kept for every function, a placed function's larger alignment filled first in
`tape_cc_function_place`) and both were built fresh:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `3d3a636b` | 174,598,904 | 174,598,916 |
| head | branch `a63d2964` | 174,623,996 | 174,624,040 |

Head is **+25,108 instructions (+0.014%)**; both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `c7095a6b…aa1b14e`, the same object as the first reading's).

## After merging main `a29a5e5a` (`g2v13.sh`, `g2v13.log`)

Main's #4599 (a lane's units through one cached tape compiler, and leaner arenas) conflicted with the branch, which
merged main again (`1bd1ef7f`: the cache's reset, preamble snapshot and declaration replay made aware of the branch's
state) and added test-tape's lane check (`db7ad37d`, the head measured). Both built fresh with the zen5 bundle's
settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `a29a5e5a` | 172,060,857 | 172,060,885 |
| head | branch `db7ad37d` | 172,127,204 | 172,127,251 |

Head is **+66,357 instructions (+0.039%)**, against +25,108 over the previous main; #4599 took main down by 2.54 M.
The extra 41K is in the range where two builds of different code differ by where clang's inlining and layout land
(a build that only added unreached code read 62.6K fewer instructions in this record's history); no variant here
attributes it. Both plain `-c` objects were written by the tape path (no bail)
and are byte-identical (SHA-256 `b4fb1ea7…9feab246`; #4599's arenas changed it from the previous readings').

## After merging main `42ad418c` (`g2v14.sh`, `g2v14.log`)

Seven more pull requests reached main while the previous merge was checked (#4607, #4573, #4564, #4563, #4566, #4559
and #4574); they conflicted with the branch only in test-tape's tables and the floors, and the branch merged main
again (`8947aebe`, the head measured; amended to `562c9a2d` with the guide's and pins' text alone, no compiled source changed). Both built fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `42ad418c` | 172,072,630 | 172,072,638 |
| head | branch `8947aebe` | 172,159,961 | 172,159,991 |

Head is **+87,331 instructions (+0.051%)**. Main moved by +11,773 from `a29a5e5a` and the branch by +32,757 from
`db7ad37d`, whose compiler code the merge left as it was (it combined test-tape's tables, which compile into
`c_tape.c`'s unit); no variant here attributes the difference. Both plain `-c` objects were
written by the tape path (no bail) and are byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous reading's).

## After merging main `f851f72c` (`g2v15.sh`, `g2v15.log`)

Main gained #4572 (inline assembly on the tape path), #4565 (`typeof` and `__auto_type`), #4558 and #4575 before the
branch was pushed, and the branch merged it (`8cc517b0`, the head measured; the step-0 floors left as main has them).
Both built fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `f851f72c` | 172,144,310 | 172,144,356 |
| head | branch `8cc517b0` | 172,209,931 | 172,209,971 |

Head is **+65,621 instructions (+0.038%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous readings').

## After merging main `9952fd75` (`g2v16.sh`, `g2v16.log`)

Main gained #4579 (`__float128`, and 128-bit integers across calls, divisions, run-time shifts and float conversions),
#4571 (weakref and musttail) and #4568 before the branch was pushed, and the branch merged it (`50c38e90`, the head
measured). #4579's 128-bit code replaced the branch's own for the same shapes (parameters, arguments, results,
division, variable shifts), so run 1's `v1-wide` reshape below is no longer in the branch. Both built fresh with the
zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `9952fd75` | 172,154,241 | 172,154,240 |
| head | branch `50c38e90` | 172,222,214 | 172,222,246 |

Head is **+67,973 instructions (+0.039%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous readings').

## After merging main `0f4fd1cc` (`g2v17.sh`, `g2v17.log`)

Main then gained #4567 (library builtins, the quiet comparisons, frame and return addresses and the thread pointer on
the tape path), and the branch merged it (`062ae4b9`, the head measured). #4567's library builtins took the numbers
the branch's x86 rows began at, which the merge moved below them. Both built fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `0f4fd1cc` | 172,383,213 | 172,383,191 |
| head | branch `062ae4b9` | 172,430,189 | 172,430,210 |

Head is **+46,976 instructions (+0.027%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous readings').

## After merging main `f537d638` (`g2v18.sh`, `g2v18.log`)

Main then gained #4583 (#4251's options on the tape path: `-fcommon`, `-fvisibility=`, `-fcf-protection`'s note,
`-fpatchable-function-entry`'s table, the stack protector and the rest), #4621 (asm labels that join a unit's symbols)
and #4643 (the foreign linker alone), and the branch merged them (`3b3d590f`, the head measured). #4583's optional
fixed sections took the places the branch's named sections began at, which the merge moved past them. Both built
fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `f537d638` | 172,458,277 | 172,458,293 |
| head | branch `3b3d590f` | 172,504,638 | 172,504,658 |

Head is **+46,361 instructions (+0.027%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous readings').

## How it got there

Run 1 (`g2v.sh`, `g2v.log`, 2026-12-08), base main `001d5514`, head the branch at `bfee7715` (+316,616, +0.181%).
Each `variants/` patch but `v1-wide` deletes one of the branch's hunks, to attribute the count (they are not
shippable): `v1-wide` moves a 128-bit integer's argument and return tests behind the rare test of a class that
isn't a scalar's.

| build | forward | head less it |
|---|---:|---:|
| base | 174,753,295 | |
| head | 175,069,919 | |
| v1-wide (the reshape) | 175,019,529 | 50,390 |
| v2-attributes (TapeAttributes' five new fields as one) | 175,011,745 | 58,174 |
| v3-initializer (a vector declaration's known value) | 175,043,218 | 26,701 |
| v4-library (the leaf builtins' declared names) | 175,042,574 | 27,345 |
| v5-function (function placement and no_builtin's end) | 175,043,995 | 25,924 |
| v6-expr (bit_cast's opening, a jump back to the operand dispatch) | 174,727,852 | 342,067 |
| v7-colon (the conditional's format arm) | 175,056,134 | 13,785 |
| v8-call-align (calls' stack and result alignment past 16) | 175,057,404 | 12,515 |

Run 2 (`g2v2.sh`, `g2v2.log`), the same base. `fix` is the branch with two wrong accepts fixed (`1fc6b94e`); `s1`
and `s2` are two shapes of bit_cast's opening over `v1` (`s1.patch`: through the expression loop's special state;
`s2.patch`: a computed jump to the operand's own case).

| build | forward | reverse |
|---|---:|---:|
| base | 174,753,295 | 174,753,299 |
| fix | 175,007,296 | 175,007,286 |
| v1 | 174,956,830 | 174,956,837 |
| s1 | 174,952,423 | 174,952,427 |
| s2 | 174,783,002 | 174,783,014 |

The branch keeps `v1` and `s2` (`514e3bd4`). `fix` reads 62,600 below `head` though it only adds code, so a
difference under about 60,000 between two builds of different code is placement, not the hunk: run 1's deletions
other than v6 are single readings within that, and only v6's 342,000 (and s2's 174,000 recovered from it) stand
above it.

G1 (the bootstrap's compile by tape against the full pipeline) has no reading yet: the stage-2 build by tape waits
on [buster#4247](https://github.com/buster14a/buster/issues/4247)'s inline assembly.
