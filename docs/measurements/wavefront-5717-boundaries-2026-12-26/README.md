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

## Serial compiler fix

[PR #6476](https://github.com/buster14a/buster/pull/6476) ends the lookahead of a function-like
name at a directive or the end of a header. An ordinary tile cut can still be followed by the opening
parenthesis. The [fixture](https://github.com/buster14a/buster/blob/9ecd7686695c9fce5b6a25560df8d3095ce7ab7b/tests/wavefront/values/pp_runs.c)
distinguishes the real function from the macro and forces several ways to produce a trailing name.

| driver | first five values |
| --- | --- |
| Buster base | 42 43 44 45 46 |
| Clang 22, GCC 14 and patched Buster | 141 142 143 144 145 |

The patch's objects for this fixture were identical at tile targets 16 through 80, 4096,
24576 and 49152. All 14 default [gates](sweep/gates.log) passed on the Ryzen 7 9700X.
QEMU was unavailable for the optional test of startup without AVX-512.

## Review follow-up on header exit

[The review](https://github.com/buster14a/buster/pull/6476#issuecomment-8090227853) exposed a second
case at header EOF. When the tile filled, the compiler could leave a header with a deferred name still
in the spill buffer. [The fix](https://github.com/buster14a/buster/commit/b112cd569c1005732548d8c6d8e493dbcc945789) makes both
post-fill header exits wait for the drain. The directive path already drains before the next lex.

[pp_spill.c](https://github.com/buster14a/buster/blob/b112cd569c1005732548d8c6d8e493dbcc945789/tests/wavefront/values/pp_spill.c)
uses four ordinary replacement lists to put 262,144 null statements before the last name of a
header and again before a directive. The first PR head (`d5ed09ccf`) gave **184** from 42 + 142.
The corrected head, Clang 22 and GCC 14 give **283** from 141 + 142.
[pp_runs.c](https://github.com/buster14a/buster/blob/b112cd569c1005732548d8c6d8e493dbcc945789/tests/wavefront/values/pp_runs.c)
repeats a parent header around the name at the end of its child. Both calls return 149.
The gate also checks a batch with the preamble pool off against standalone objects.
Both fixtures gave byte-identical objects at 16 through 80, 4096, 24576 and 49152, and in
a local check using `--wf-pipe`. The [14 default gates](review-sweep/gates.log) passed on the 9700X.
QEMU was unavailable for the optional test of startup without AVX-512.

### Placement sweep after review

All 64 placements passed the 1% gate. The worst ratio was **1.0064** for radbin at p1584.
The corpus means ranged from 0.9982 to 1.0014. No placement required the eight-copy retest.
The runner timed out waiting for the host after 62 placements and resumed the last two using
the same manifest (`47f3fa604da891d6`). The standard report verified all samples.

The sweep compares `b112cd569` with merge base `ba27ff747`. The commands below apply to this
revision too. See the [report](review-sweep/report.md), [manifest](review-sweep/manifest),
[raw samples](review-sweep/raw), [placements](review-sweep/build.log) and [run log](review-sweep/run.log).

### Placement sweep before review

The 64 cells passed the 1% gate. The slowest ratio of head to base was **1.0097** for SQLite
at p1056. The eight corpus means range from 0.9989 to 1.0032. No cell required a second run.
The manifest pins `9ecd76866` and its merge base `ba27ff747`. The next PR commit changes only
the design document.

See the [report](sweep/report.md), [manifest](sweep/manifest), [raw samples](sweep/raw),
[placements](sweep/build.log) and [run log](sweep/run.log). The benchmark measures the change
to the serial compiler. The timings say nothing about parallel speedup. The guide's
[standard sweep](https://github.com/buster14a/buster/blob/9ecd76866/docs/commands/wavefront-timing.md#timing-and-code-placement-wf_bench-wf_padc)
built all 16 drivers and ran 25 rounds at each placement. The tool ran directly on the 9700X with
the shared lock for each hold. Log copies omit queue messages about other sessions and abbreviate
the work directory to `WORK`.

Commands from the Buster tree, with the frozen corpus and pinned dependencies in `INPUTS`.
Run each build and the gate under `exclusive.sh` on the shared machine. The sweep runner takes
the lock itself and reads the owner, title and issue link from the three lines of `owner`.

```sh
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates
clang -O2 tools/wavefront/wf_bench.c -o build/wf_bench -lm
build/wf_gates --arch vector --inputs "$INPUTS" --tmp "$WORK/gates"
BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk \
    build/wf_bench --sweep build "$WORK/sweep" "$INPUTS"
cd "$WORK/sweep"
printf '%s\n' codex-5717 'Macro state and directive boundaries (#5717)' https://github.com/buster14a/buster/issues/5717 >owner
./wf_bench --sweep run .
```
