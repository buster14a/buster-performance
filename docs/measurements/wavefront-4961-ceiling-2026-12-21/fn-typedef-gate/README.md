# The search for a function typedef runs only when the parsed type is one (#5817, buster PR #5818)

Ryzen 7 9700X, CPU 2, pinned clang 23.1.4. The change tests the parsed specifier type before `wf_spec_fn_typedef_cold`
walks the specifiers (#5740 ran the walk on every declaration once a unit had seen a function typedef, which glibc's
`<stdio.h>` declares).

## The merged head against its parent (`final-head/`)

- base: `f6e67882f945a10b75a3d7546b358a6629b4e535`
- head: `d449b0436e8ec64c13a3d80a5b74eb16b23f1e5a`, whose only parent is the base
- drivers built by `rebuild6.sh`; SHA-256 at placement 0: base `0b43fb3e379de9b38c9cf541982c525e4867a034473bd96229b431b7108d2126`,
  head `e3ffb81cb9cd302d0a93e633087034baa2cf329b42853db9c20b0f12966c348a`

`wf_bench --pair --copies 4 --reps 13`, after-itself ratio of the arms' means at three hot-section placements, with the
base's spread between its copies (`final-head/pair/*.raw.xz`, read with `../scripts/rawsum.py`):

| | 0 | 48 | 1040 |
| --- | ---: | ---: | ---: |
| `radbin_main.c` | 0.986 (0.08%) | 0.987 (0.28%) | 0.986 (0.36%) |
| `lnk.c` | 0.988 (0.83%) | 0.987 (0.59%) | 0.992 (0.08%) |
| musl, 1,336 units | 0.989 (0.31%) | 0.990 (0.73%) | 0.996 (0.28%) |
| `raddbg_main.c` | 0.995 (0.23%) | 0.995 (0.49%) | 0.996 (0.18%) |
| `sqlite3.c` | 0.996 (0.36%) | 1.001 (0.26%) | 0.998 (0.29%) |
| `shell.c` | 0.996 (0.12%) | 0.998 (0.39%) | 0.998 (0.70%) |
| Lua, 33 units | 0.998 (0.28%) | 1.002 (0.34%) | 1.001 (0.47%) |

`final-head/cold-counters.txt`: medians of 21 alternating cold runs. User instructions fall by 3.16 M on `radbin_main.c`,
3.17 M on `lnk.c`, 4.99 M on musl and 3.45 M on `raddbg_main.c`; the other three change by 0.1 M or less.

## The first timing (`summary.txt`, `pair/`)

Taken before the unused `seen_fn_typedef` flag was removed from `WfEngine`, so on a slightly different layout than the
merged head. The PR's review asked for the run above, which was made after the merge. The two agree: at placement 0
`radbin_main.c` read 0.986 in both, `lnk.c` 0.988 in both, musl 0.994 and 0.989, `raddbg_main.c` 1.000 (with one copy at 1.018)
and 0.995. Stage counters of that build on `raddbg_main.c`: `FILE_SCOPE` 16.3 to 15.6 M cycles and 75.4 to 72.1 M
instructions, `FUNC_BODY` 164.58 to 164.40 M instructions, the other stages' instructions unchanged.
