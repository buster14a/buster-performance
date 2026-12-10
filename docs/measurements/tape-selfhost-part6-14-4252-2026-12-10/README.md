# buster#4252 parts 6 to 14: G2, CI's tape rows, sanitizers, planted faults, stage 2 and census (2026-12-10)

Parts 6 to 14 of [buster#4252](https://github.com/buster14a/buster/issues/4252) (the compiler's own source by the tape
path), on branch `claude/affectionate-dijkstra-rurb43`. That branch was restarted from main `2d6aa2acc` after #4824
(parts 4 and 5) merged. Then main `2701996d8` was merged into it (`8856af9c3`), with `d72ae50c3` fixing a call that
the merge broke. The commits:

- 7aa57bd42 part 6 (functions in sections of their own; #4802)
- 8a72360e2 part 7
- 0048ef207 part 8
- 3d25e55b1 part 9, and 0056ca873 part 9's isfpclass mask
- 30e78364e part 10 (#4801)
- c99b39c54 part 11 (SOURCE_DATE_EPOCH, #4251)
- 3ba9577c9 part 12
- 8591425df part 13, and de8647ac8 its tests
- aa0055af4 part 14 (naked functions), and a3300a527 its planted faults' fix
- 1a10b0bf2 naked parameters never unused
- 104bf2b10 license headers
- 000e04337 part 13's G2
- 8856af9c3 the merge of main
- d72ae50c3 the merge's fix

The scripts are in scripts/ and ran from a cloud container (4 CPUs, AVX-512). Timings ran on the 9700X under
exclusive.sh with `taskset -c 2`.

## G2: sqlite3.c's plain -c on the 9700X (g2/)

`compiler measure-compile --runs 3`, each build's median of 3 runs of user instructions, in the order forward, reverse,
forward (g2/g2.sh, the parts 4 and 5 record's). Builds are znver5 Release with the zen5 bundle's settings
(scripts/zen5-build.sh); sha256 in g2/binaries.sha256, every run in g2/g2-all.txt. Every build writes sqlite3.c's
object by the tape path with 0 bails. Within each main, every object is the same: `f1e06f26…` before the merge,
`784acb90…` after it.

| build | tree | instructions:u |
|---|---|---|
| base | main 2d6aa2acc | 178,213,464 – 178,213,510 |
| v12 | parts 6–12 (3ba9577c9) | 178,219,283 – 178,219,362 |
| v13 | + part 13 and its tests (de8647ac8) | 178,245,756 – 178,245,762 |
| head | + part 14 and its fixes (104bf2b10) | 178,245,821 – 178,245,858 |
| fix | + part 13's G2 (f1d63083e, the tree of 000e04337) | 178,237,065 – 178,237,099 |
| fix2 | fix, the note folded into the vectors' test (7fde6d9e0, not kept) | 178,238,934 – 178,238,937 |
| fix3 | fix, the note finding its initializer itself (not kept) | 178,271,899 – 178,271,912 |
| nohook | fix without the declaration's call of the note (diagnostic) | 178,221,924 – 178,221,953 |
| nostore | fix without the two stores in tape_cc_init_store (diagnostic) | 178,240,476 – 178,240,482 |
| base3 | main 2701996d8 | 178,522,294 – 178,522,315 |
| head3 | the branch after the merge (d72ae50c3) | 178,546,700 – 178,546,703 |

- **The branch is +23.6K over main before the merge and +24.4K after it (+0.014%).**
- By part: 6 to 12 take +5.8K, 13 takes +26.4K (+17.8K after its G2 commit), and 14 takes +70.
- Part 13's G2 commit (-8.7K) drops the zero mark from tape_cc_init_store's common path. The declaration derives it
  from the value the store now keeps. The const locals' count shares frame_count's reset at a function's start.
- What remains of part 13 is its note's test, one per initialized local: without the call (nohook), the build reads
  +2.6K over v12. Two re-shapings read worse and aren't kept: fix2 (+1.9K) and fix3 (+34.8K). The two stores aren't
  the cost: nostore reads 3.4K higher than fix.
- The per-symbol profile (`perf record -c 2000`) kept 1.4% of the samples (throttled), too few to attribute 10K-scale
  deltas. The variants above did instead.

## CI's five tape rows and the sanitizers (rows/)

scripts/rows.sh (rows-r6.sh) runs CI's five tape sections, cut from the tree's own `tools/ci/correctness.tests`, through
the compiler's own `parallel`.

- At 104bf2b10 (scripts/final-r6.sh, final-r6.out), each with 0 sanitizer reports:
  - Develop (rows/final-develop.out): 5 passed;
  - ASan Release (rows/final-address.out): 5 passed;
  - MSan Release (rows/final-memory.out): 5 passed;
  - `test-tape --cross-check`: passed.
- At d72ae50c3, the merged head (scripts/final3-r6.sh, final3-r6.out; rows/merged/), each with 0 sanitizer reports:
  - Develop: 5 passed;
  - ASan Release: 5 passed;
  - MSan Release: 5 passed;
  - `test-tape --cross-check`: passed;
  - `check-call-graph` (Release): passed.

## Planted faults (faults/)

Part 14's naked functions, each fault built into the Develop compiler and judged by `compiler test-tape`'s exit.

- faults14.sh (faults14.out): 24 faults, 22 caught. The two survivors removed their lines as redundant:
  - N9: `function_noreturn` set for a naked function. A naked function with a result takes the `-Wreturn-type` branch
    anyway, where the frame's bit passes it, and a void one never does.
  - N17: the homes test. tape_cc_census gives no body with asm a home.

  Looking for an input that reached N17 found a real gap: a parameter named in `sizeof` or `__builtin_constant_p` in a
  naked function. clang refuses it, and the path took it. It now leaves (tape_cc_asm_naked_first).
- faults14b.sh (faults14b.out), on the new scan and the moved rewind: 5 faults, 5 caught.

## Partial stage 2 and census (stage2/, census/)

Both use the bootstrap's options: census/flags.txt, `tools/ci/selfhost.c`'s less -O3, -Wall and -Werror. Both also set
its `SOURCE_DATE_EPOCH`, 1792454400, which part 11 lets the tape path take.

- Stage 2 at d72ae50c3 (stage2/merged/) and at 104bf2b10 (scripts/stage2-r6.sh; stage2/status.txt, stage2/units.tsv),
  the same at both: 40 of 49 units by tape, 0
  failures. It links, and every smoke command passes, test-tape, test-tape-stream and benchmark-builtins included.
- Census at d72ae50c3 (census/merged/) and at 104bf2b10 (scripts/census.sh; census/census-loud and census/census-w), the
  same at both: 40 of 49 without -w, 42 with it.
  The 9 units left, by first reason (census-loud/bails.txt):
  - main.c: the x86 semantics harness's asm template;
  - main_unit_frontend.c, c_parser_benchmark.c: a conditional of two enums' values;
  - main_unit_types.c: a -Winitializer-overrides false positive (padding after a braced list's members designated
    backward);
  - main_unit_checker.c, main_unit_backend.c, c_checker_benchmark.c: a pointer object's compare-exchange;
  - main_unit_check_builtins.c: _BitInt;
  - c_tape.c: the debug probe's "i"(function) operand.
