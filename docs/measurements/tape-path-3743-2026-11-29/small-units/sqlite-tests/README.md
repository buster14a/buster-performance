# SQLite's own tests on the object the tape path makes (buster#3743, 2026-11-30)

`sqlite3.c` is the unit the tape path was built for, and until now its object had been run on four SQL scripts.
This directory has SQLite's own tests on it: the shell's CLI tests, and the Tcl suite through `testfixture`, its
per-PR subset and its full permutation, each against clang's build as the repository's `test-sqlite` and
`test-sqlite-testfixture` compare their other builds.

Everything here but the `sqlite3.c` counts and CI's two heading times ran in the session's container (4 CPUs), the
Tcl suite as a user other than root; the seconds given for it are that container's wall clock, not benchmark
timings. SQLite is 3.53.2 (the corpus's amalgamation; its tree at `ccc132c`, fetched by
`tools/ci/fetch-sqlite.sh`), Tcl is Ubuntu's `tcl8.6-dev` 8.6.14. The suite ran three times, as `main` moved under
the work the same day:

| run | the compiler | where |
| --- | --- | --- |
| first | `main` at `cde94d260` with `scripts/isnan-1.patch` and the harness's first version | `results/full`, `results/subset` |
| merged | buster#3831's head `d119a9823` (the builtin merged with `main`'s first part of #3820) and the harness | `results/full-merged` |
| final | `main` at `8cd2830d7` (buster#3831 merged, and #3820's second part) with `scripts/sqlite-tape-build-2.patch`, the harness as buster#3849 has it (`1ebf43100`) | `results/final` |

buster#3849 merged on 2026-12-01 (`ddc1c7390`, on a `main` with #3820's third part too). On that tree the shell's
row, `testfixture`'s own cases and the Tcl subset passed here by the plain and by the ASan build of the compiler
before the queue's rows did.

## The result

| | clang `-O0` | Tier 0 | `--tier1` | the tape path |
| --- | --- | --- | --- | --- |
| the shell: SQLite's 9 CLI tests and the repository's 4 scripts | the reference | the same output | the same | **the same** |
| the Tcl suite's subset: 1,215 scripts, 45,614 tests | all pass | the same | the same | **the same** |
| the full permutation, first run: 1,451 scripts | 0 errors of 1,031,351 tests | 0 of 1,031,348 | 0 of 1,031,339 | **0 errors of 1,031,330 tests** |
| the full permutation, merged run | 0 errors of 1,031,330 tests | the same | the same | **0 errors of 1,031,324 tests** |
| the full permutation, final run | 0 errors of 1,031,351 tests | 0 of 1,031,366 | 0 of 1,031,372 | **0 errors of 1,031,369 tests** |

"The same" is the commands' own comparison: every script with clang's state, error count and test count
(`results/*/jobs-*.txt`, a line a script). The totals differ in `test/crash.test` alone, whose count is random
(897 for clang's first run and 876 for the tape path's; 897 and 915 in the final one) and which the command sets
aside for that.

In the first run the tape path wrote all 86 units' objects of its `testfixture`: the amalgamation, `tclsqlite-ex.c`
and 84 of SQLite's test and extension sources (`results/full/command.log`). In the later runs it wrote 85:
[`main` moved](#main-moved-twice-under-the-work).

## Two things on the way

**A command that links ignores `--tape`.** The first run added `--tape` to the shell's one command and to
`testfixture`'s `CFLAGS`, and passed: because the driver tries the tape path for one unit to an object alone, and
both programs are compiled and linked in one command. `results/link-mode.txt`: the shell built so is byte for byte
the one built without `--tape`; `testfixture` was Tier 0's. So the patch builds the tape path's programs from
objects (`-c --tape`, then a link by the driver, which takes the path's objects), and **reads each object's
`.comment`**, which says `buster tape` for that path's: `sqlite3.c`'s must in both programs, the shell's line says
which path wrote `shell.c`'s, and `testfixture`'s counts how many of its units' objects are the tape path's.
`testfixture` is one compile-and-link command of SQLite's Makefile, so its `CC` is a script the harness writes
(`results/full/tape-cc.txt` is the first version's; the final one is in `scripts/sqlite-tape-build-2.patch`).

**`__builtin_isnan`.** With that check in, the first real run failed where it should: the path had written 85 of
86 objects and left `sqlite3.c` (`results/before-isnan.txt`). `testfixture` is built by SQLite's `configure`, whose
`sqlite_cfg.h` defines `HAVE_ISNAN`; `sqlite3IsNaN` then calls `math.h`'s `isnan`, which glibc defines as
`__builtin_isnan (x)`, and the path had no such builtin ("a name that isn't declared"). The shell's own build has
no configure header and never reached it. buster#3831 adds the builtin: a value compared with itself (`ucomiss`,
`ucomisd`, or `fucomip st(0), st(0)` for a `long double`), the result the parity flag. `programs/n1.c` is
`test-tape`'s program for it (32052715 for 7, by clang at `-O0`, at `-O2` and under its sanitizers, and by the
path); `scripts/fault4.py scripts/faults10.py` plants eight faults in it, each of which fails a case
(`results/faults10.log`).

No fault of the generated code came out of SQLite's tests: after the two fixes that Lua's suite and the random
functions led to ([lua-suite](../lua-suite/README.md), [random-functions](../random-functions/README.md)), a
million of SQLite's own tests run on the path's object as they do on clang's.

## `main` moved twice under the work

Another session's strictness work (buster#3820: the tape path leaves a unit clang has a warning for, since it prints
none itself) merged in two parts while this was in review. After the first, the path leaves `shell.c` and
`tclsqlite-ex.c`, each for a `-Wconstant-conversion` warning of clang's. So the harness requires what the test is
for, **`sqlite3.c`'s object by the tape path in both programs**, and says which of the others are: the shell's line
reads "shell.c: left to the full pipeline", `testfixture`'s "the tape path wrote 85 of its 86 units' objects,
sqlite3.c's among them". The second part (#3844) changed the generator's conversions and assignments again, which
is why the suite ran a third time, on the tree the pull request is on.

`sqlite3.c`'s count moved with them: 157.63 M instructions and 63.6 M user cycles before the strictness, 163.69 M
and 65.6 M with its first part ([below](#sqlite3c-on-the-9700x-for-the-builtin)), and #3844's own baseline reads
163,182,938.

## The harness's own cases

A check that a build is the tape path's is worth what its failure is worth, so the inventory's rows run both
commands where they must fail (`results/final/shell-row.log`, `stand-in-taken.txt`, `stand-in-left.txt`):

- **The shell's row** builds a `sqlite3.c` the path leaves (a case range, which the other builds compile): the tape
  path's build must fail there, with the other three built.
- **`testfixture`'s row** runs the command on a stand-in tree that needs no Tcl (`tests/sqlite/testfixture-stand-in`
  in the pull request: its `configure` writes a Makefile that compiles one file to an object and then compiles and
  links the others with it in one command, as SQLite's does, with an option that ends as a source's name does,
  `-DNAME=x.c`). With a `sqlite3.c` the path takes, the tape path's `CC` must split the command into 2 units'
  objects, both that path's, and the program must run; with one it leaves, the command must fail at that build,
  before any run.
- **Fourteen faults** planted in the harness one at a time (`scripts/faults11.py`, `results/faults11.log`): the
  check dropped, every object read as the tape path's, the compiles without `--tape`, the `CC` never splitting, an
  option ending in `.c` taken for a source or dropped, the count ignored, and so on. Each fails one of the two
  rows. The first round caught 12: the stand-in's option was `-DNAME="x.c"` then, which ends in a quote, and
  nothing tested the rule for options; it is `-DNAME=x.c` now.
- **An older gap** came out of the stand-in: without `--subset`, a run in which the runner ran no script passed
  ("0 scripts, 0 tests by clang -O0's testfixture, all passed"). The nightly job runs without a subset. It fails
  now ("ran no script"), and a planted fault that takes the check out is one of the fourteen.

## What the tape path's build costs a run

In this container: `testfixture`'s tape build took 10 s (configure, 86 compiles, the link) where Tier 0's took 9,
and its subset's run 7 s like the others'; the full permutation's run took 8:19 (clang's 8:24, Tier 0's 8:05,
`--tier1`'s 6:40). The shell's is two compiles, a link and thirteen script runs.

In CI, on a hosted runner (buster#3849's own run against buster#3831's, both on an EPYC 9V45, the `vector` plain
row's first shard): the Tcl subset's heading took 49.6 s with the four builds and the stand-in cases where it had
taken 40.6 s with three, and the shell's 7.1 s where it had taken 6.1 (`results/final/ci-headings.txt`).

**In the merge queue** (buster#3849 merged on 2026-12-01 at 08:35 UTC; its candidate against the one before it,
started half a minute apart, `results/final/queue-headings.txt`), where a row's shard drew the same CPU both times:

| row | the runner's CPU | three builds | four builds | more |
| --- | --- | ---: | ---: | ---: |
| `vector`, plain: the Tcl subset's heading | EPYC 9V74 | 49.8 s | 66.5 s | 16.7 s |
| `vector`, plain: the shell's heading | EPYC 9V74 | 8.1 s | 10.5 s | 2.4 s |
| `vector`, ASan: the Tcl subset's heading | EPYC 9V74 | 59.7 s | 89.2 s | 29.5 s |
| `vector`, MSan: the Tcl subset's heading | EPYC 9V45 | 51.2 s | 62.5 s | 11.3 s |

The TSan and the `native` plain shards drew different CPUs in the two runs (67.8 s on a 9V74 and 69.1 s on a 9V45;
39.9 s on a Xeon 6973P-C and 69.4 s on a 9V74) and say nothing exact. The pull request's description had put the
sanitizer rows at "about 10 to 25 s" from the cost tables: ASan's is above that.

Where a sanitizer row's extra time goes, in this container with the ASan build of the compiler: `testfixture`'s
`configure` takes 3.4 s by Tier 0 and 5.0 s through the tape path's `CC`, and its `make` 6.4 s and 12.6 s (with the
plain build 0.3 and 0.45 s, 6.1 and 6.2 s). The tape path's build is 86 compiler processes where Tier 0's is one,
and a process of the ASan build costs about 70 ms more to start and end. Running the script's compiles four at a
time would take back about 4 s of the ASan row's 29.5 and nothing of a plain row's: most of a fourth build's cost
is what any build costs (configure, the amalgamation's generation, the subset's run).

## `sqlite3.c` on the 9700X, for the builtin

`scripts/chain-nan1.sh`, under the lock; `results/prod-cde94d260.log` and `prod-isnan-1.log` (30 runs twice):
`main` 157,629,334 and 157,629,386 instructions and 63.62 to 63.70 M user cycles; with the builtin 157,630,414 and
157,630,439 and 63.43 to 63.44 M. 1,050 instructions more: one more name interned when a compile starts.

Again after the merge with `main`'s strictness (`scripts/chain-nan2.sh`, `isnan-2.patch`; `results/prod-a2136077f.log`
and `prod-isnan-2.log`): `main` at `a2136077f` 163,692,498 and 163,692,503 instructions and 65.61 and 65.63 M user
cycles; with the builtin 163,686,931 and 163,686,932 and 65.48 and 65.82 M. The builtin is inside the gate's half
a percent either way, and the queue's own count passed.
