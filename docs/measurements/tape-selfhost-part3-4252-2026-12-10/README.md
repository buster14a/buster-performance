# buster#4252 parts 2 and 3: census, G2, CI's tape rows, sanitizers and planted faults (2026-12-10)

Parts 2 and 3 of [buster#4252](https://github.com/buster14a/buster/issues/4252) (the compiler's own source by the tape
path), as one pull request of two commits on main 10c7d0acd:

- af6d10b80, the [#4748](https://github.com/buster14a/buster/issues/4748) fix (the front's nodebug hint, the same in a
  piped and a plain compile);
- 242b8da9a, the bootstrap's units, parts 2 and 3. Its tree is c3892e75a's on the branch `wip/4252-part3`, where every
  check below ran.

The scripts are in scripts/. They ran from a cloud container (4 CPUs, AVX-512) and, for timings, on the 9700X under
exclusive.sh with `taskset -c 2`.

## Census (census/)

scripts/first2.sh compiles each of the 49 units of `./build.sh print-sources` (census/sources.txt) one at a time with
the bootstrap's options (census/flags.txt, `tools/ci/selfhost.c`'s, less -O3, -Wall and -Werror) and `-w`, `-c --lanes
1`, by the head's Develop build. Each unit's exit, and whether its object's `.comment` says the tape path wrote it, is
in census/status.tsv; each first reason a unit left at is in census/bails.txt.

- **The tape path writes 22 of the 49 units.** The other 27 leave first at the reasons in bails.txt: 7 an attribute the
  path doesn't know (`preserve_most`, `naked`), 6 `#pragma clang section`, 5 a name that isn't declared, 2 an x86
  builtin's non-ICE constant, 2 `-Wformat`'s field width, 2 a compound literal in a constant, and 1 each a function's
  section, a floating product's sum (#4451) and a 128-bit conditional.
- census/piped22.out (scripts/piped22.sh): each of the 22 compiled again with `--tape-pipe` gives the census's plain
  object: 22 the same, 0 different.

## G2: sqlite3.c's plain -c on the 9700X (g2/)

Command (corpus sqlite3.c 0a409f16…): `compiler measure-compile --runs 3 --instructions-baseline … -- -c
-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite
$sqlite/sqlite3.c`, the median of 3 user instructions, each binary in two orders. Compilers: znver5 Release with the
zen5 bundle's settings (scripts/zen5-build.sh: BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld
BUSTER_BAKE=0 BUSTER_PGO=0).

### Result (g2/g2nk.out, scripts/g2nk.sh; repeated for head3, nk, AB and headvar in g2/g2nk-pre.out)

| build | forward | reverse |
|---|---:|---:|
| main 10c7d0acd | 175,599,061 | 175,599,071 |
| fix, af6d10b80 | 175,597,406 | 175,597,397 |
| **head, c3892e75a (the PR's tree)** | **175,611,703** | **175,611,694** |
| head3, cc56cdaae (the head before the kinds record went) | 175,666,899 | 175,666,890 |
| AB, 2b971a0e8 without the kinds record | 175,667,796 | 175,667,806 |
| headvar, 2b971a0e8 (before tape_cc_constant_token was always inlined) | 175,721,077 | 175,721,063 |

The head is +12.6K over main (+0.007%), +14.3K over the fix. Every binary's sqlite3.c object is written by the tape path
with 0 bails. main's and the fix's object is c18fe1aa…, and the part 3 builds' object is f1e06f26…: #4745's fix writes the
-Wall variant's member stores through r10 in the plain unit too.

### Attribution

- Commit by commit (g2/bisect3.out, scripts/bisect3.sh and bis3.sh; zen5 builds of each step from #4665's head
  fbeb60f5b, 171,130,2xx): part 2 +56.6K (10794993f); constant_p of a parameter, range designators and alignof +45.6K
  (712c14977); enumerators past INT64_MAX +7.2K (5d0dcfb0e); atomic min/max, fshl/fshr 0; 128-bit arguments and the
  -Wall stores -3.6K (37f8f988c). The merges of main read main's own steps.
- Variants on 2b971a0e8's tree, each taking one cost away with every helper still referenced (g2/var3.out,
  scripts/var3.py, var3.sh, var3m.sh; head 175,721,040): A, the per-attribute kinds update, -33.7K; B, the
  per-declaration kinds record, -38.9K; AB, both, -53.2K; R, range designators, -54.7K; P, the parameters'
  BUSTER_TAPE_LOCAL_PARAM bit, -6.5K; L, `__alignof__`'s look at an object, -1.4K.
- R's 54.7K was not the designators' work: their tape_cc_constant_token call made it a second caller, and clang stopped
  inlining it into tape_cc_initializer. The head with it always inlined (Rfix2, g2/var4m.out, scripts/var4m.sh) read
  -55.5K, R's -54.7K and more; it is commit cc56cdaae.
- The kinds record (AB) existed for one fact: an attribute declared after its function's definition. On the compiler's
  own sources, only two declarations did that. scripts/redecl-scan.py ran clang -E on each of the 49 units and listed
  each function declaration with an attribute after the function's definition in that unit (redecl/scan.out,
  redecl/hits/). There were 0 in 43 units, and 2 in each of the 6 `c_tape*.c` units: `tape_cc_decay_slow` in c_tape_values.c and
  `tape_cc_bail_warning` in c_tape_builtins.c, both redundant. The PR deletes those two lines and the record (c3892e75a),
  and the tape path leaves there as on main. The probe (kindsprobe/) built main's check with a marked reason: no unit's
  first reason was it (census-bails.txt), and among the rows only test-tape's own cases for the shape reached it
  (rows.out). The removal read -55.2K against head3 (nk against head3 in g2/g2nk.out), as much as AB's -53.2K.
- What is left: 6.5K (P) and 1.4K (L) by variant; the other 4.7K has no variant, and the enumerators' commit read +7.2K.

The zen5 binaries' SHA-256 are in g2/binaries.sha256 (bis-: the commit-by-commit builds; var-: the variants; zen5-: main,
the fix, head3 and the head). They are not kept here: each is its commit or variant (scripts/var3.py) built by
scripts/zen5-build.sh.

### The fix's cost (#4748)

On two units that include the intrinsic headers (the frozen corpus's headers, `perf stat -r 9`, g2/g2nk.out):
tests/tape/raw-nodebug/intrinsics.c 46.21M → 31.35M instructions:u (main → fix), and a unit of `#include
<immintrin.h>` alone 40.51M → 25.50M. The head is within 16K of the fix on both, with the fix's objects; main's piped
intrinsics.c object is not its plain one, the fix's and the head's are.

## K1, a surviving planted fault, classified (k1/)

K1 empties the front's lazy-line scan (front_raw_names_open), so every lazy macro's nodebug hint says "no". It survives
test-tape and the differential row at c3892e75a (faults/). scripts/k1cmp.sh compared it in 2b971a0e8's tree (var-K1
against binp3/head), whose plain and piped intrinsics.c object, d10f9889…, is c3892e75a's (g2/g2nk.out). It compiled intrinsics.c and an immintrin.h-only unit with the head
and with K1, plain, piped, -g, -g piped and -S. The immintrin.h-only unit is the same in every mode. intrinsics.c differs
in every mode, and piped equals plain under each build. k1/intrinsics-S.diff shows the difference: 4 of the 22 deferred
intrinsic wrappers are emitted in another order, with the same code in each function. The DWARF subprograms
(k1/*.subprograms) and symbols (k1/*.syms) list the same names. So the fault changes only emission order and cost: with
K1, intrinsics.c reads 39.69M instructions:u against the head's 31.38M (var3.out). A wrong hint costs instructions and
writes no wrong object.

## CI's tape rows (rows/)

scripts/rowsp3.sh cuts CI's five tape sections from the tree's tools/ci/correctness.tests and runs them with
`parallel` (4 jobs) by each build: Develop, then ASan and MSan Release builds, whose reports go to a directory each
(scripts/final-nk.sh).

- Develop (rows/rows-nk-develop.out): 5 of 5 sections pass. Floors measured (step 0 keeps main's pins): tests/ 1,019
  (pin 932); with -Wall 879 (805), -Wall -Wextra 872 (803), the same less
  -Wunused-parameter and -Wsign-compare 880 (809), -Wpedantic -Wformat=2 990 (961); musl math 350 (pin 350);
  -S tests/ 1,016 (pin 931, 3 left: two symbols of one name, twice, and a section name with a backslash); -S musl 1,466
  (pin 1,398); every piped object the plain one.
- ASan Release (native-address-O3, rows/rows-nk-address.out): 5 of 5 sections pass, the same counts and floors as
  Develop's, 0 sanitizer reports.
- MSan Release (native-memory-O3, rows/rows-nk-memory.out): 5 of 5 sections pass, 0 sanitizer reports.
- The chain (scripts/final-nk.sh) was stopped at the container's background time limit after the MSan build; scripts/
  final-nk2.sh ran its remaining steps (rows/final-nk.out has both).

## Planted faults (faults/)

scripts/faults4.py plants each fault in the head's tree, rebuilds Develop, and runs test-tape, then the differential
row where test-tape passes. A fault is caught when either fails. faults/faults4-nk.out has the run, and
faults/summary.tsv each fault's first failing line (the run's own line quotes test-tape's first line, which for N4 and
W2 is a passing summary). **18 of 19 are caught**:

- P1, P2, `__builtin_constant_p` of a const local and of a typedef pointers' difference: taken where the path must leave.
  P3, of loads through parameters: linux/swab.h's shape refused.
- R1, a range one element short: a wrong run value. R2, a range past its array (clang's error): taken.
- A1, `__alignof__` of an array aligned below its type: taken where the path must leave.
- N1, N2, enumerators past INT64_MAX: the unsigned long enum refused. N3, an enumerator counted on from UINT64_MAX:
  taken. N4, the small-value test of a wide enumerator: an object differing with -g.
- M1-M3, atomic min and max's condition, old or new value and extreme operand: wrong run values.
- F1, fshl/fshr's argument count: fshr of two vectors refused for another reason than clang's error.
- W1, W2, 128-bit arguments for parameters of other types: a wrong run value; linked/wide-caller.c refused.
- K3, the nodebug hint kept past its nested macro's redefinition: a missing function entry with -g.
- Q1, the fast member store loading into rcx: the -Wall variant's object differs (#4745).

K1 survives: see k1/ above.

### Part 2's faults (faults/part2/)

Part 2's families (inline definitions after inline declarations, 128-bit conditionals and overflow, clrsb and
frame_address, cpu_supports, elementwise, reduce and convertvector, x86 immediates) had their planted faults rerun at
part 2's head 402a7c6a5 (head-faults.py over head-kept.json: every earlier list's fault whose text the head still had,
and the head's forms of rewritten ones). The run is head-faults.txt, -b and -c, and head-verdicts.md has the verdicts.
Of 177, 161 were caught, 4 didn't build (-Werror forms; see below) and 12 survived, each with a verdict:

- equivalent: clrsb's shift and or, and convertvector's prefix copies (cv-faults2-verdicts.md);
- unreachable guards at the tape/driver boundary (cpu-vec-verdicts.md, head-verdicts.md);
- caught once cases were added: memset's typedef (post/add-typedef-cases.py), and cpu_supports() with no argument.

### Eight more faults on c3892e75a (faults/faults5/)

scripts/faults5.py ran each alone on c3892e75a: Develop build, test-tape, then the tests/ differential where marked D.
faults5-nk.out and faults5-ew.out hold the outcomes, and each fault's logs are beside them. 4 caught, 4 survived.

- Part 2's four that didn't build, in forms that keep every function used:
  - the open scan's three calls (wip-h:41-43, here PO1-PO3): caught;
  - the elementwise argument count's lower bound (h:ew-none, here EW1): caught, as fshr of two vectors and max of
    one, clang's errors, no longer leave.
- IL1 and IL2 fault the PR's inline-mark check (sym_inline_low): its validity test always true, and the mark's lowest
  symbol never recorded. Both survived, because the declaration record's own rules (tape_cc_decl_end) already refuse
  what it guards:
  - A declaration that takes the mark from an older symbol redeclares a name bound as a global before the record began.
  - Pass 1 refuses any binding that existed before the record, other than a typedef's, an enumerator's or a builtin's.
    Pass 2 refuses a new binding, or a new global, to a symbol older than the record's own.
  - inline-probe/: an IL1 build with prints (il1-probe.diff) ran a lane of three units (inline-1.c and inline-2.c
    define lane_inline plainly; inline-3.c inline), also with the name spelled through a macro (lane-m) and `##`
    (lane-c). The header is recorded in the second unit and would be replayed in the third. Each time the record saw
    inline_low 7 below sym_start 8, pass 1 refused it on lane_inline's pre-existing global binding (kind 3), and the
    third unit left as it does alone.
  - The check stays: it can only refuse a record.
- PL1 and PL2 (post/post-faults.py's h:lib-kind and h:lib-decoration) fault tape_cc_library_compatible, which part 2's
  memset check uses. That function is main's line, unchanged by the PR.
  - PL1 drops the kind test, which both callers' function-class test already implies.
  - PL2 drops the decoration test (pl2/: q1-q4, pl2.out, run-disassembly.txt). A qualified function type of a library
    name then stays on the path, as in `typedef int F(int); const F abs;`, and calls the library's abs. The head leaves
    there, with a -Wincompatible-library-redeclaration reason clang doesn't give. The full pipeline and clang expand the
    builtin: same value, other code.
  - clang's only warning there is -Wignored-qualifiers, #4744's known `const F f;`, which both paths miss (q5.c is that
    shape for a name that isn't a library function's: kept by the head, silent).

## Call graph, partial stage 2 and whole inventory

- `./build.sh check-call-graph --config Release` (rows/call-graph.txt): 49 translation units, 58,435 functions,
  386,044 calls, 0 cycles, 9 allowed.
- Partial stage 2 (scripts/stage2p3.sh, stage2/): each of the 49 units compiled by the head's Develop build with the
  bootstrap's options less -O3, -Wall and -Werror and without SOURCE_DATE_EPOCH (#4251), so the tape path writes what
  it takes: 20 units (stage2/units.tsv), the rest by the full pipeline, every exit 0. Without -w, c_files_benchmark.c
  and c_preprocessor_benchmark.c leave too (the census's 22 less those two). It links, and its 14 smoke commands,
  test-tape, test-tape-stream and benchmark-builtins exit 0 (stage2/status.txt).
- The whole inventory (scripts/inventory-nk.sh; inventory/inventory-nk.out.xz) on the head's Develop build, 4 jobs:
  176 sections, 160 passed, 3 skipped, 13 failed (inventory/failed.txt). Ten of them are inventory/failed-on-main-build.txt's,
  the sections main's Develop build failed in this container. The other three (the
  frozen SQLite and preprocessor corpus checks against clang, the corpus oracle's accounting) print their command's
  usage under the section's SOURCE_DATE_EPOCH=1792454400 after this container's restart. They fail the same alone
  (inventory/three-alone.out), and main 10c7d0acd's zen5 build does the same. The SQLite check passes on the head
  without SOURCE_DATE_EPOCH.
