# The spine's census (buster#3703): how often the text between two directive lines cannot be read alone

The direct path's redesign ([buster's `docs/direct-path-redesign.md`](https://github.com/buster14a/buster/blob/main/docs/direct-path-redesign.md)
([buster#3702](https://github.com/buster14a/buster/pull/3702)),
[buster#3703](https://github.com/buster14a/buster/issues/3703)) puts the front on lanes in its step 4: one lane, the
spine, reads the directive lines in order and gives the text between them (a stretch) to other lanes as tasks, each
with its version of the macros' bindings. Its "What would refute it" names a spine that cannot run ahead of the text
more often than C's undefined case, and asks `sqlite3.c` and the corpus's units how often that happens before step 4
is built. This record counts it, with what `c_direct` itself does on every unit of the frozen corpus that takes the
direct path.

- **Revision:** buster main `96d30523f534ae389df51447fd1fca223b86f056`.
- **Host:** a claude.ai cloud container (Intel Xeon @ 2.10 GHz, AVX-512, 4 CPUs). Counts, not timings: nothing here
  ran on the 9700X, and the only cycles below are the redesign page's own, applied to these counts.
- **Builds:** `./build.sh --config Release` with CI's toolchain (clang 23.1.4, `tools/ci/session-toolchain.sh`),
  `native`: the base, and the census build with `patches/c_direct-census.diff` applied.
- **Inputs:** the frozen corpus of `tools/ci/fetch-corpus.sh` (`preprocessor-391e729af658-ci.tar.zst`, sha256
  `ceb39bf9…98c2`, verified), its `sqlite3.c` sha256 `0a409f16…e23d`; Lua 5.4.8 (`lua-5.4.8.tar.gz`, sha256
  `4f18ddae…29ae`, the 9700X job's pin); c-testsuite at `5c7275656d751de0e68b2d340a95b5681858ed07`; buster's own
  `tests/` and `src/`, `tools/` at the revision above.

## The units

`scripts/run.sh` runs each unit through the driver's default `-c` (the product's choice of path), once with the census
build and once with the base:

| corpus | options | units | direct |
| --- | --- | ---: | ---: |
| `sqlite3.c` | the corpus's headers and pinned predefines, `-std=gnu17` and the 9700X job's `-D`s | 1 | 1 |
| `shell.c` | the corpus's headers, `-std=gnu17` | 1 | 0 |
| Lua 5.4.8's `src/*.c` | the corpus's headers, its Makefile's `-std=gnu99 -O2 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX` without its warnings | 34 | 33 |
| musl's `src/*/*.c`, `src/*/x86_64/*.c` | the 9700X job's musl options, `-std=c99` | 1,355 | 1,011 |
| the same | `-std=gnu99` | 1,355 | 1,011 |
| c-testsuite's `single-exec` | the corpus's headers, `-std=gnu17` | 220 | 192 |
| buster's `tests/**/*.c` | the same | 4,793 | 322 |
| buster's `src/**/*.c`, `tools/**/*.c` | the same, `-I src -fwrapv -funsigned-char -fno-strict-aliasing` | 1,204 | 23 |
| **all** | | **8,963** | **2,593** |

**The census build changes nothing:** both builds give all 8,963 units the same status, object (by hash) and path
(`results/run.log`, `SAME`; `results/objects.tsv.zst`). Every refused unit's reason is in `results/summary.txt`
("the units by outcome") and `results/units.tsv.zst`.

## What the patch records

`patches/c_direct-census.diff` (measurement only; it is not for the compiler) makes `c_direct` write, where
`BUSTER_DIRECT_CENSUS` names a file, an event a line (the format is at the top of the patch's block in
`c_direct_lex.c`): each file pushed and popped, each directive's lines with the stream's count and the bindings' count
before and after, each skipped group, each binding, each function-like macro's call or bare name met in the text with
where its `)` ends, each line-start `#` read as a call's `(` or argument or inside arguments skipped unread, each
builtin macro expanded, each `#pragma`'s name, each `assert(x);` reduction that read the stream's last token, and at
the end the lookups of names bound more than once and the stream's kinds. `census/census.c` reads the events against
the units' bytes: it makes the stretches (the text between one boundary and the next, a boundary being a directive's
lines, a skipped group, or a file's start or end), counts their bytes, raw tokens (its own scalar lexer) and stream
tokens, matches each call's parentheses in the text, and classifies each `#include` by where the stream stands there.

Two checks against the redesign record (`direct-redesign-2850-2026-11-28`, main `cc7d4ffb`): `sqlite3.c`'s main file
has 6,798 active directives and 1,915 skipped groups, and its 157 distinct headers 697,372 bytes, as there. The stream
is 673,650 tokens here against 673,391 there (the revisions differ). Every call whose `)` the front reports is where
the text's own match puts it (`call-end-differs`: 0).

## Results

`results/summary.txt` has every count by corpus and for all of them; `results/cases.txt.zst` each case found, with the
outcome of its unit, its place and its line; `results/stretches.tsv.zst` a line a stretch (its file, bytes, raw and
stream tokens, and the spine's work since the stretch before: directives, their lines, skipped bytes, files pushed);
`results/sqlite3-events.txt.zst` `sqlite3.c`'s own events. Paths are written `CORPUS/`, `INPUTS/` and `BUSTER/`.

In the 2,593 direct units (main files and headers apart where it matters):

| | `sqlite3.c` | all direct units |
| --- | ---: | ---: |
| 1. calls of function-like macros named in the text (main, headers) | 10,784, 1,443 | 16,064, 19,648 |
| ... whose arguments cross a directive line, by the text | 0 | 0 |
| ... a line-start `#` the front read as an argument, or inside arguments it skipped unread | 0 | 0 |
| a function-like macro's bare name as the last token before a directive line | 0 | 0 |
| 2. `__COUNTER__` outside a directive; `__INCLUDE_LEVEL__`, `__BASE_FILE__`, `__DATE__`, `__TIME__` | 0 | 0 |
| 3. `_Pragma`; `#pragma push_macro`, `pop_macro` acted on (the predefines' two `push_macro` lines a unit are skipped, as the direct path skips them) | 0 | 0 |
| 4. `#include` lines not between file-scope declarations | 0 of 306 | 8 of 54,478, all inside an initializer |
| 5. `__LINE__` expanded (in the text itself, from a macro's body or argument); `__FILE__`; `#line` | 9, 207; 0; 0 | the same: `sqlite3.c`'s alone |
| 6. names bound more than once | 92 | |
| ... main text's lookups, of them to such a name, of them after its second binding | 237,637, 24, 20 | 435,303, 1,780, 1,767 |
| ... headers' text lookups | 17,279, 1,954, 1,132 | 2,778,123, 21,257, 7,389 |
| ... headers' rescans (a name's macro state asked again in an expansion) | 35,410, 8,721, 3,770 | 463,779, 21,751, 7,841 |
| +. `assert(x);` reductions that read a token of an earlier stretch | 121 of 5,328 | 121 |

- A binding is a `#define`, or an `#undef` of a defined name. The redesign record's 145 names for `sqlite3.c` also
  counted an `#undef` of a name not defined, which changes no answer.
- In the refused units: 43 line-start `#` read as arguments and 20 `__COUNTER__`, all in buster's own preprocessor
  tests (`tests/preprocessor/cases/`, `tests/carets/embedded-directives.c`, `tests/units/root-image/`); `_Pragma`
  refused 16 units and `#pragma push_macro` 8, all tests.
- The 8 includes inside an initializer are musl's ctype tables (`static const unsigned char table[] = {` then
  `#include "alpha.h"` in `iswalpha.c`, `iswpunct.c` and twice in `wcwidth.c`, in each `-std`).
- The names bound more than once that headers ask about are glibc's `<math.h>` machinery: `_Mdouble_`,
  `__MATHCALL_NAME`, `_Mret_` and `_Marg_` are bound 16 to 26 times as `<bits/mathcalls.h>` is read once per
  floating type.

### The stretches

`sqlite3.c` (the only direct unit whose main file passes the redesign's 256 KB for lanes):

| | stretches with tokens | p10 | p25 | p50 | p75 | p90 | p99 | max |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| main file, bytes | 2,883 | 57 | 155 | 533 | 1,846 | 4,773 | 20,378 | 96,006 |
| main file, stream tokens | | 8 | 19 | 61 | 198 | 495 | 2,195 | 14,230 |
| headers, bytes | 1,214 | 19 | 30 | 116 | 246 | 567 | 1,346 | 3,876 |
| headers, stream tokens | | 2 | 2 | 20 | 44 | 102 | 306 | 417 |

5,831 stretches of the main file and 6,136 of the headers hold no token (blank lines and comments between directive
lines). 63% of the main file's text bytes are in stretches of 4 KB or more and 23% in stretches of 16 KB or more.
Consecutive stretches taken as one task until it holds a target of text:

| target | tasks (main file) | the largest | stretches a task, at most |
| ---: | ---: | ---: | ---: |
| 4 KB | 684 | 99,615 bytes, 1.8% | 36 |
| 16 KB | 263 | 106,576, 1.9% | 67 |
| 32 KB | 146 | 125,833, 2.2% | 83 |
| 64 KB | 79 | 103,423, 1.8% | 141 |

Bytes are a fair proxy for a task's work on `sqlite3.c` (0.94 stream tokens a raw token in its main file), not on
every unit: a 66-byte stretch of `tests/driver/tier1_frame_scopes.c` expands to 208,896 stream tokens.

### The headers apart

`sqlite3.c`'s 222 pushes of 157 files: 924,343 bytes read, of which text 504,282 (54.6%, 1,214 stretches, 48,629
stream tokens: 7.2% of the stream), directive lines 231,386 (25.0%: 6,351 directives, 8,325 lines) and skipped groups
188,687 (20.4%: 777). Across all direct units the headers are 19.9% text, 47.9% directive lines and 32.2% skipped
groups (musl's headers are mostly `#define`s).

### The spine against the lanes: an estimate

`census/spine_sim.c` (`scripts/sim.sh`, `results/spine-sim.txt`) replays `sqlite3.c`'s stretches in order: before each,
the spine's work since the last (directives, files pushed); each stretch a lane's work by its stream tokens; consecutive
stretches a task at a target of bytes, ready when the spine has passed it; the spine on its own core, taking tasks once
done. Its costs are the redesign page's budget (main `cc7d4ffb`, the 9700X at 5.5 GHz) divided by this census's counts,
so they are allocations, not readings:

- a directive, 441 cycles (the main file's directive lines, 3.00 M, over 6,798);
- a stream token, 31.3 (the main file's text 12.85 M, macro stops 2.60 M, expansions 3.93 M and scalar tokens 0.17 M,
  over its 625,021 stream tokens);
- a header's push, 15.0 K: the headers' 7.78 M less their text at that rate (1.52 M), their directives (2.80 M) and
  their skipped bytes at the main file's rate (0.12 M), over 222 pushes. This is a remainder (search, guards,
  mapping), not a measurement;
- skipped groups 0 on the spine (pass A's list); the lanes' work 1.027, 1.077 and 1.27 times at 2, 4 and 8 lanes (the
  prototype's tasks' growth);
- the plan's: 221 a directive (1.5 M), 26.4 a stream token ((13.0 + 3.5) M), 8.7 K a push (the headers' 4.5 of 7.8).

On one lane the model sums to 30.3 M cycles against the measured front's 32.4 M (the predefines and pass A are not in
it). On eight lanes the spine's own reading is 9.2 M cycles and a lane's share of the text 3.35 M: the front ends at
10.7 M to 11.1 M for targets of 4 KB to 64 KB, bound by the spine. With the plan's costs, 4.9 M and 2.8 M, ending at
6.6 M. Of the 10.8 M the page's spine row counts (the headers' whole 7.8 M and the main file's directive lines), the
headers' text is 1.5 M.

## Running it again

```sh
git -C BUSTER apply patches/c_direct-census.diff    # in a worktree of buster at 96d3052, then ./build.sh --config Release
clang -O2 -o census/census census/census.c
clang -O2 -o census/spine_sim census/spine_sim.c
scripts/run.sh CENSUS_COMPILER CORPUS INPUTS BUSTER out BASE_COMPILER
scripts/sim.sh census/spine_sim out/stretches.tsv
```

`run.sh` runs `census/census` last (`CENSUS` names another); `INPUTS` holds `lua-5.4.8/` and `c-testsuite/`. `CENSUS_JOBS` sets the units at once (the CPUs otherwise). The whole run took 2 min 20 s on the
container's 4 CPUs; the events are 333 MB and are not kept here but for `sqlite3.c`'s.
