# buster#4252 parts 4 and 5 (redone): G2, CI's tape rows, sanitizers, stage 2 and census (2026-12-10)

Parts 4 and 5 of [buster#4252](https://github.com/buster14a/buster/issues/4252) (the compiler's own source by the
tape path), redone after the session that first wrote them ran out of usage before pushing them. The branch
`claude/affectionate-dijkstra-rurb43` is, on main 4f3b71780 (#4794):

- 20aac12a5, part 5: the bootstrap's swaps, hints and streams;
- 99961320a, part 4: `preserve_most`'s functions;
- dbbe3eb31, a merge of main 369531bca;
- a2969ffa5 and b12aedfed, part 4's G2: the frame's rarer parts set once per unit, and a function designator's address
  check kept a leaf.

Every check below ran at b12aedfed, before main's later merges (a conflict in `c_tape_linked_test.c`'s program list,
which both sides added to).

The scripts are in scripts/. They ran from a cloud container (4 CPUs, AVX-512) and, for timings, on the 9700X under
exclusive.sh with `taskset -c 2`.

## G2: sqlite3.c's plain -c on the 9700X (g2/)

Command (corpus sqlite3.c 0a409f16…, g2/g2.sh): `compiler measure-compile --runs 3 --instructions-baseline
compile-instructions.txt -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5
-DSQLITE_ENABLE_RTREE -I$sqlite $sqlite/sqlite3.c`: the median of 3 runs' user instructions, each compiler in the order
forward, reverse, forward. Compilers: znver5 Release with the zen5 bundle's settings (scripts/zen5-build.sh:
BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0), sha256 in
g2/binaries.sha256.

| build | g2.out | g2b.out | g2c.out | g2d.out |
|---|---|---|---|---|
| base: main 369531bca | 176,292,040 / 029 / 022 | 176,291,990 / 292,035 / 292,024 | 176,291,991 / 292,030 / 292,020 | 176,291,985 / 292,034 / 292,036 |
| head: dbbe3eb31 (parts 4 and 5, merged) | 176,320,642 / 632 / 624 | 176,320,623 / 644 / 640 | | |
| headA: a2969ffa5's tree | | 176,315,972 / 289 / 277 | 176,315,298 / 287 / 300 | |
| **headB: b12aedfed's tree** | | | **176,307,499 / 435 / 432** | **176,307,437 / 437 / 440** |
| p5only: 369531bca with part 5 alone | | | | 176,291,977 / 966 / 974 |

- **b12aedfed is +15.4K over main (+0.009%).** Part 5 alone is flat (-40); the rest is part 4's.
- dbbe3eb31 read +28.6K. Two causes, each found from a per-symbol `instructions:u` profile (g2/prof.sh;
  g2/base.syms and g2/headB.syms are main's and the head's):
  - a2969ffa5 (-5.3K): `TapeCC.frame_rare` was stored at every function's placement. It is now set once per unit and
    recomputed only on the placed path.
  - b12aedfed (-7.9K): the new `preserve_most` check made `tape_cc_function_address` save three registers and test the
    symbol's marks twice. It runs at every function designator's decay. One combined test (`sym_calls & DEPRECATED |
    placed_count`) with a tail call to `tape_cc_function_address_rare` keeps it a leaf.
- Every binary writes sqlite3.c's object by the tape path with 0 bails, and every object is the same, f1e06f26….

## CI's five tape rows and the sanitizers (rows/)

scripts/rows.sh runs CI's five tape sections, cut from the tree's own `tools/ci/correctness.tests`, through the
compiler's own `parallel`. scripts/final-p45.sh ran them at b12aedfed (final-p45.out):

- Develop (rows/develop.out): 5 passed, 0 failed. The tape path writes 1037 of tests/'s C files with -c, and -S's
  text of 1034 assembles to the -c object (0 differ). c-testsuite: 1466 of 1524, all of them the same. `--tape-floor`
  could go from 931 to 1034 and from 1398 to 1466.
- `test-tape --cross-check` (rows/test-tape-cross-check.log): passed.
- ASan Release (rows/address.out) and MSan Release (rows/memory.out): 5 passed each, and 0 sanitizer reports.
- `check-call-graph` (Release) was still building when this record was written; the pull request's CI runs it.

## Partial stage 2 (stage2/)

scripts/stage2.sh compiles every unit with b12aedfed's Develop build and the bootstrap's options less -O3, -Wall and
-Werror, without `SOURCE_DATE_EPOCH` (#4251). It links them as `tools/ci/selfhost.c` does and runs stage 2's commands.

- 24 of the 49 units are the tape path's (stage2/units.tsv), with 0 failures. The census (below) adds `-w` and counts
  29. The other five leave only where warnings are on, each at its first narrowing read of a const local in a
  compound literal's member (`tape_cc_init_store`: "a const object's read an implicit conversion narrows, whose value
  clang may fold (-Wconstant-conversion)", #4584). loud/reasons.tsv has each unit's reason, from b12aedfed's Develop
  build with the stage-2 options.
- The link and every command pass (stage2/status.txt): the smoke tests, `test-tape`, `test-tape-stream` and
  `benchmark-builtins`.

## Census (census/)

scripts/census.sh compiles each of the 49 units of `./build.sh print-sources` (census/sources.txt) one at a time, with
the bootstrap's options (census/flags.argv, `tools/ci/selfhost.c`'s, less -O3, -Wall and -Werror) and `-w`, `-c
--lanes 1`. It used part 4's Develop build, 99961320a, before the merge of main; at b12aedfed, stage 2's 24 units
(without `-w`) and the five that leave only with warnings on (loud/) are the same 29. census/status.tsv has each
unit's exit and whether the tape path wrote its object; census/bails.txt has each first reason.

- **The tape path writes 29 of the 49 units**, against 22 on main 4f3b71780.
- The other 20 leave first at: 8 `#pragma clang section` (the `main_unit_*` units), 4 a name that isn't declared
  (`__builtin_elementwise_abs` and `_sub_sat` from the intrinsic headers), 2 a function's own section, 2 a compound
  literal in a constant, 2 `naked`, 1 a floating product's sum (#4451) and 1 a 128-bit conditional with a constant a
  conversion looks at.
