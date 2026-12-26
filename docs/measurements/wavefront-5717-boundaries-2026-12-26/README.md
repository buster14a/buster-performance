# Versioned text runs and two missed effects

[Wavefront #5717](https://github.com/buster14a/buster/issues/5717) asks which text runs can expand
independently. These are small correctness experiments. The original prototype and its six-workload
measurements are unchanged.

## Four closed runs

[clocks.c](clocks.c) expands one input with Buster's own lexer, interner and macro expander. It then
materializes the visible definitions for each of four runs in a fresh engine, expands them in each of
the 24 possible orders and joins them in source order. The clock indexes hand-written binding intervals.
Each run ends in a semicolon. There are no includes, counter reads or stateful operators in the text.

| clock | A expands to | CAT(C,L) expands to | logical location |
| --- | --- | --- | --- |
| 0 | B | CL | part0.c, line 10 |
| 1 | 18 | CL | part1.c, line 20 |
| 2 | B | 19 | part2.c, line 30 |
| 3 | 18 | 19 | part3.c, line 40 |

The serial input defines, saves, undefines and restores B. Every run also exercises recursive suppression
and stringification after argument expansion. All **24 of 24** schedules reproduced the serial token kinds
and spellings. The negative control used clock 3 for all four runs and differed. See [clocks.log](clocks.log)
for the tokens in `kind/byte_count:spelling` form. This single-thread experiment tests the supplied bindings.
Concurrent publication, discovery of dependencies, arbitrary cuts and rollback remain untested.

With Buster at [9ecd76866](https://github.com/buster14a/buster/commit/9ecd7686695c9fce5b6a25560df8d3095ce7ab7b),
run from the Buster tree with `record` pointing here. Clang 22.1.8 on an AMD EPYC 9V74 passed both
an unoptimized build and the sanitizer build below.

```sh
mapfile -d '' -t flags < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
clang "${flags[@]}" -O1 -fno-omit-frame-pointer -fsanitize=address,undefined \
    -fno-strict-aliasing -fsigned-char -Wall -Wextra -Werror -Wno-unused-function \
    -Isrc "$record/clocks.c" -o build/clocks -lm
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 build/clocks
```

## Effects produced by token pasting

Build [ppspine.c](https://github.com/buster14a/buster-performance/blob/782242fd9/docs/measurements/wavefront-5717-digest-spine-census-2026-12-21/scripts/ppspine.c)
from the original record (Git blob `ead06ea082eb175636c8d7521c154f177d652e5f`). From this directory,
with `ppspine` on PATH, compare its answers to Clang 22.1.8 and GCC 14.2.0.

```sh
ppspine --census --dump-macros /tmp/choice-macros choice.c
grep '^CHOICE ' /tmp/choice-macros
ppspine --census made-pop.c
clang -std=c17 -E -P choice.c
gcc -std=c17 -E -P choice.c
clang -std=c17 -E -P made-pop.c
gcc -std=c17 -E -P made-pop.c
```

- [choice.c](choice.c) pastes `__COUNTER__` twice in text and once in a directive. The census reports
  `counter_in_text 0`, `counter_in_if 1` and zero uses of a text macro reaching `__COUNTER__`.
  Its macro dump has `CHOICE 0`. Both reference preprocessors give initializers `0, 1, 1`, as does
  Buster's object. The first two increments select the other branch.
- [made-pop.c](made-pop.c) pastes `_Pragma` in a macro that restores a saved binding in the middle of
  a run. The census reports zero literal and reachable uses. Both reference preprocessors give `2, 1, 1`.
  Buster diagnoses the unsupported macro-stack operator. The serial regression suite checks that a
  pasted operator also reaches that diagnostic.
