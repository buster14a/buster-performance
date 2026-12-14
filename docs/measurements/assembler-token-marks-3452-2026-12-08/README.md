# The assembler's tokens as columns: registers packed before classification, statement ends and operand commas as bits (buster#3452)

2026-12-08, the 9700X (`benchpress`), Release builds under `exclusive.sh`, CPU 2, against main `251d76b91`.
For [buster#3452](https://github.com/buster14a/buster/issues/3452)'s open item, the scalar operand grammar.

## What was measured

Main's assembler reads its tokens three times one at a time before and while it parses: a loop copies each short
word's bytes for the register classification (`asm_cache_registers`), `asm_parse` walks each statement's tokens to its
end, and `asm_instruction` walks them again for the commas between operands. The lexer also counts the statements' ends
in a pass of its own. The forms of these, each a patch on main (`patches/`):

| Form | The registers' cache | Statement ends and operand commas |
| --- | --- | --- |
| a1 | every token's eight bytes gathered, eight records at a time, and classified | main's walks |
| b1 | a1's | three bits a token from the kinds' bytes, 64 at a time (`asm_token_marks`); the parser takes the next set bit |
| m1 | main's loop | b1's, with a pass of its own for the kinds' bytes |
| c1 | the short words packed into a queue first, eight queued words gathered and classified at a time | b1's |
| c2 | c1's | b1's, with the fixtures and without the lexer's wrapper |
| final | c1's | c2's on main `a75915175`, with the deeper test streams: what [buster#4548](https://github.com/buster14a/buster/pull/4548) lands |

## Result

c2 takes 0.87 to 0.91 of main's lexing and parsing on sqlite3.c and Lua's `lvm.c` by gcc 16.2.1 and clang 23.1.1
`-O2 -S` (0.95 to 0.96 of a whole assembly), and 0.89 to 0.96 on `benchmark-assembler`'s four workloads from 16
functions. The rows of one function read the same to the microsecond, which is the benchmark's resolution there; no row
is slower. The A/A control (main's compiler copied twice) reads 0.98 to 1.03.


Final gate (gate-4, seven rounds): c2 against main

| Row | main lex + parse (ms) | c2 lex + parse (ms) | c2 / main | A/A | main total (ms) | c2 total (ms) | c2 / main | A/A |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3-gcc | 29.537 | 25.817 | 0.874 | 1.001 | 75.691 | 71.922 | 0.950 | 1.007 |
| sqlite3-clang | 32.797 | 28.765 | 0.877 | 0.996 | 80.522 | 76.583 | 0.951 | 0.999 |
| sqlite3-clang-intel | 38.822 | 35.483 | 0.914 | 0.999 | 86.848 | 83.474 | 0.961 | 1.001 |
| lvm-gcc | 0.506 | 0.454 | 0.897 | 1.000 | 0.981 | 0.930 | 0.948 | 1.002 |
| lvm-clang | 0.603 | 0.547 | 0.907 | 1.000 | 1.146 | 1.086 | 0.948 | 1.001 |
| att-1 | 0.003 | 0.003 | 1.000 | 1.000 | 0.008 | 0.008 | 1.000 | 1.000 |
| att-4 | 0.012 | 0.012 | 1.000 | 1.000 | 0.025 | 0.025 | 1.000 | 1.000 |
| att-16 | 0.046 | 0.044 | 0.957 | 1.000 | 0.095 | 0.093 | 0.979 | 1.000 |
| att-64 | 0.187 | 0.176 | 0.941 | 1.005 | 0.382 | 0.371 | 0.971 | 1.003 |
| att-256 | 0.749 | 0.705 | 0.941 | 0.999 | 1.531 | 1.493 | 0.975 | 1.003 |
| att-1024 | 2.997 | 2.829 | 0.944 | 1.005 | 6.156 | 5.999 | 0.974 | 1.001 |
| att-2048 | 6.933 | 6.432 | 0.928 | 1.002 | 14.787 | 14.295 | 0.967 | 0.998 |
| mixed-1 | 0.003 | 0.003 | 1.000 | 1.000 | 0.007 | 0.007 | 1.000 | 1.000 |
| mixed-4 | 0.011 | 0.010 | 0.909 | 1.000 | 0.024 | 0.023 | 0.958 | 1.000 |
| mixed-16 | 0.042 | 0.039 | 0.929 | 0.976 | 0.090 | 0.087 | 0.967 | 0.989 |
| mixed-64 | 0.165 | 0.158 | 0.958 | 1.030 | 0.355 | 0.349 | 0.983 | 1.017 |
| mixed-256 | 0.673 | 0.631 | 0.938 | 0.984 | 1.451 | 1.409 | 0.971 | 0.990 |
| mixed-1024 | 2.664 | 2.517 | 0.945 | 1.007 | 5.813 | 5.696 | 0.980 | 1.001 |
| mixed-2048 | 6.302 | 5.748 | 0.912 | 0.990 | 14.291 | 13.811 | 0.966 | 0.998 |
| registers-1 | 0.002 | 0.002 | 1.000 | 1.000 | 0.005 | 0.005 | 1.000 | 1.000 |
| registers-4 | 0.007 | 0.006 | 0.857 | 1.000 | 0.019 | 0.018 | 0.947 | 1.000 |
| registers-16 | 0.025 | 0.024 | 0.960 | 1.000 | 0.070 | 0.069 | 0.986 | 1.000 |
| registers-64 | 0.102 | 0.095 | 0.931 | 1.010 | 0.282 | 0.274 | 0.972 | 1.004 |
| registers-256 | 0.412 | 0.387 | 0.939 | 0.998 | 1.143 | 1.116 | 0.976 | 1.005 |
| registers-1024 | 1.673 | 1.560 | 0.932 | 0.987 | 4.634 | 4.516 | 0.975 | 0.991 |
| registers-2048 | 3.827 | 3.529 | 0.922 | 0.998 | 10.485 | 10.212 | 0.974 | 0.999 |
| simd-1 | 0.004 | 0.004 | 1.000 | 1.000 | 0.008 | 0.007 | 0.875 | 1.000 |
| simd-4 | 0.017 | 0.016 | 0.941 | 1.000 | 0.028 | 0.026 | 0.929 | 1.000 |
| simd-16 | 0.069 | 0.063 | 0.913 | 1.000 | 0.107 | 0.101 | 0.944 | 1.000 |
| simd-64 | 0.279 | 0.252 | 0.903 | 1.000 | 0.433 | 0.407 | 0.940 | 1.002 |
| simd-256 | 1.118 | 1.019 | 0.911 | 1.000 | 1.752 | 1.654 | 0.944 | 0.995 |
| simd-1024 | 4.487 | 4.061 | 0.905 | 1.001 | 7.002 | 6.598 | 0.942 | 1.002 |
| simd-2048 | 10.043 | 8.908 | 0.887 | 1.004 | 15.767 | 14.633 | 0.928 | 1.002 |

The forms (gate-2 and gate-3, five rounds each): lex + parse over main's

| Row | A/A (gate-2) | a1 | b1 | m1 (gate-2) | A/A (gate-3) | m1 (gate-3) | c1 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3-gcc | 1.000 | 0.997 | 0.971 | 0.988 | 1.001 | 0.983 | 0.870 |
| sqlite3-clang | 1.000 | 1.016 | 0.997 | 0.990 | 1.002 | 0.986 | 0.875 |
| sqlite3-clang-intel | 1.000 | 1.005 | 0.978 | 0.979 | 1.002 | 0.981 | 0.921 |
| lvm-gcc | 0.998 | 0.947 | 0.953 | 1.012 | 1.002 | 1.016 | 0.895 |
| lvm-clang | 0.995 | 0.967 | 0.972 | 1.012 | 1.002 | 1.015 | 0.907 |
| att-1 | 1.000 | 1.333 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| att-4 | 1.000 | 1.083 | 1.083 | 1.000 | 1.000 | 1.000 | 1.000 |
| att-16 | 1.000 | 1.043 | 1.043 | 1.000 | 1.000 | 1.022 | 0.957 |
| att-64 | 1.000 | 1.027 | 1.016 | 0.989 | 1.000 | 0.989 | 0.936 |
| att-256 | 0.999 | 1.033 | 1.019 | 0.999 | 1.003 | 0.997 | 0.941 |
| att-1024 | 1.003 | 1.031 | 1.018 | 1.006 | 1.001 | 0.998 | 0.947 |
| att-2048 | 1.002 | 1.031 | 1.033 | 0.978 | 1.001 | 0.975 | 0.925 |
| mixed-1 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| mixed-4 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 0.909 |
| mixed-16 | 1.000 | 1.000 | 0.952 | 1.000 | 1.000 | 0.976 | 0.929 |
| mixed-64 | 1.000 | 0.994 | 0.970 | 1.006 | 1.000 | 0.994 | 0.952 |
| mixed-256 | 1.020 | 1.021 | 0.989 | 1.011 | 0.987 | 0.987 | 0.939 |
| mixed-1024 | 1.005 | 1.001 | 0.964 | 1.013 | 0.996 | 0.998 | 0.953 |
| mixed-2048 | 1.012 | 0.983 | 1.004 | 0.972 | 0.993 | 0.967 | 0.922 |
| registers-1 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| registers-4 | 1.000 | 1.000 | 0.857 | 0.857 | 1.000 | 0.857 | 0.857 |
| registers-16 | 1.000 | 0.923 | 0.923 | 1.000 | 1.000 | 1.000 | 0.923 |
| registers-64 | 1.000 | 0.981 | 0.951 | 1.000 | 0.990 | 0.990 | 0.913 |
| registers-256 | 1.002 | 0.947 | 0.945 | 1.005 | 1.007 | 1.020 | 0.944 |
| registers-1024 | 1.007 | 0.972 | 0.962 | 1.006 | 1.008 | 1.007 | 0.924 |
| registers-2048 | 1.006 | 0.990 | 0.969 | 0.996 | 1.002 | 0.999 | 0.908 |
| simd-1 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| simd-4 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 0.941 |
| simd-16 | 1.000 | 1.043 | 1.000 | 0.971 | 1.014 | 1.000 | 0.942 |
| simd-64 | 0.986 | 1.014 | 0.972 | 0.951 | 0.996 | 0.957 | 0.911 |
| simd-256 | 1.000 | 1.042 | 1.070 | 0.967 | 0.986 | 0.954 | 0.905 |
| simd-1024 | 1.000 | 1.046 | 1.018 | 0.970 | 1.000 | 0.969 | 0.918 |
| simd-2048 | 0.998 | 1.022 | 0.968 | 0.934 | 1.003 | 0.942 | 0.899 |


## The change on the newer main

`patches/final.patch` is the pull request's change to the sources, on main `a75915175` (which took
[buster#4545](https://github.com/buster14a/buster/pull/4545)'s change to the assembler meanwhile). `gate-5`, five rounds
of it (`c3`) against that main: lexing and parsing 0.868 to 0.908 on the five inputs (sqlite3.c by gcc 29.637 ms to
25.716 ms, a whole assembly 76.075 ms to 71.939 ms), 0.882 to 0.957 on the workloads from 16 functions, no row above
1.000 below that; the A/A control reads 0.985 to 1.022 on those rows. `test-assembler --cross-check` of that build
against the 9700X's GNU as 2.47: 2,002,694 checks, 0 failures.


`lex` and `parse` are summed because the statements' count moves from the lexer's phase to the parser's.

## What each form showed

- **a1, every token classified: mixed.** It wins on `lvm.c` (0.95 to 0.97) and the `registers` workload, and loses on
  `att` (1.03 to 1.04) and `simd` (1.01 to 1.05). In its profile (`profile-variants/a1-asm_parse_source-asm.txt`) the gather
  is 27% of the pass and the classification's compares the rest: a classification runs for every eight tokens, where
  main's runs for every eight short words.
- **m1, the marks alone: a tie to a small win, and 1.012 to 1.016 on `lvm.c`** in both gates, beyond its A/A
  (0.995 to 1.002). Sizes from 64 functions read 0.93 to 1.02.
- **c1, the words packed first: a win at every size.** The queue gives the classification whole vectors of words, and
  the copy loop with its call and its branch on each token's kind is gone.

`profile-main/` has main's phases and precise-sample profiles on sqlite3.c by gcc and clang: of a whole assembly,
`asm_instruction` is 9.5%, `asm_parse` 6.2%, the registers' cache (`asm_parse_source`) 6.2%, the lexer's count
(`asm_lex_source`) 2.3% and `asm_expression_mode` 3.4%; the matcher and the layout are the larger half.

## What stays scalar

The operands themselves: `asm_operand`, `asm_expression_mode` and `asm_decorations` read one statement's tokens at a
time, as before. With the marks an operand's tokens are known before it is read, so a form that reads a statement's
operands by its tokens' kinds (the shapes of [the earlier census](../assembler-operand-grammar-3452-2026-12-07):
registers and immediates alone 41% of sqlite3.c by gcc's instructions, a base register with or without a displacement
31%, one symbol 21%) can start from them ([buster#4549](https://github.com/buster14a/buster/issues/4549)). The earlier record's two measured forms (AT&T rows through the Intel batch:
1.00 to 1.09; the alias compare: a tie) stand.

## Found on the way

`gcc -O2 -S -masm=intel` of sqlite3.c did not assemble on main `251d76b91`: `call [QWORD PTR "aSyscall"[rip+56]]` was
refused as `unclosed address` ([buster#4542](https://github.com/buster14a/buster/issues/4542), fixed since by
buster#4545), so that input is in no gate.

## Planted faults

`scripts/faults.py` plants one fault at a time in the new code (the queue of short words, its gather and its stores;
the marks' masks, prefix sums, restart and bitmaps; `asm_next_mark`; the parser's use of the marks), builds Develop and
runs `test-assembler`. Each fault keeps every variable used, so that `-Werror` builds it.

- On c2 (`faults/status-c2.txt`), 56 faults: 52 fail checks, 3 never finish (the test is stopped at 300 s: a mark that
  is found before its start, a statement's end that is not past its prefix, and the kinds read from the ends' column)
  and 1 did not build (`shallow-always`, a tautology the compiler refuses).
- `shallow-always` replanted in a form that builds (`scripts/faults2.py`) passed c2's fixtures: 1,983,143 checks, 0
  failures in the cloud session's Develop build. The guard it removes matters from 192 open delimiters, where a byte's
  count of them comes round, and the made streams' runs reached 150. One round in four now nests to about 256 and 512
  deep and stays there, and the fault fails 513 checks.
- On the final change (`faults/status-final.txt`), the 56 faults again: 53 fail checks and the same 3 never finish.
  None passes.

## Files

- `patches/`: the five forms, each `git apply`s on main `251d76b91`; `final.patch` on `a75915175`.
- `scripts/`: `setup.sh` (the trees and the inputs' commands), `mk.sh` (a form's Release build), `gate.sh` (the
  rounds: fresh copies on tmpfs each round, the order rotating by round, one lock hold a round), `chain*.sh` (the
  order they ran in), `cross.sh`, `prof1.sh` and `prof2.sh`, `faults.py` and `faults2.py`, `summary2.py` and `tables.py` (the
  tables above:
  `python3 scripts/tables.py .`).
- `gate-1` (one round: a1, b1), `gate-2` (five: a1, b1, m1), `gate-3` (five: m1, c1), `gate-4` (seven: c2), `gate-5`
  (five: the final change on the newer main): `rows.txt`
  has a line a run (`round compiler row lex parse match layout encode/link object total CFI`, ms), `summary.md` each
  form's lex + parse over main's with the lowest and highest round.
- `faults/`: each planted fault's build status, test status and the test's summary line.
- `profile-main/`, `profile-variants/`: `perf record -e cycles:pp` on sqlite3.c by gcc (and by clang for main).
- `compilers.sha256`, `inputs.sha256`: the binaries and the inputs, which are not kept; `scripts/setup.sh` and
  `scripts/mk.sh` make them.
