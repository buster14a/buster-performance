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
