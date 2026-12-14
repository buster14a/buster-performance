# The RAD Debugger's units on the tape path: #3743's four changes together on the 9700X

The four speed-ups of the RAD Debugger's units on the tape path, measured together against the tree they started from: `main` at `76a77abcd` with [buster#3883](https://github.com/buster14a/buster/pull/3883)'s fixes, which brought the five units back onto the path (`fix`, `76a77abcd` with #3883's compiler sources, [`fix3883-src.patch`](scripts/fix3883-src.patch)), against the same base with #3883, [#3900](https://github.com/buster14a/buster/pull/3900) (a static table's one-token entries), [#3904](https://github.com/buster14a/buster/pull/3904) (the units' files), [#3911](https://github.com/buster14a/buster/pull/3911) (a system header's function-like macros read where they are first used) and [#3914](https://github.com/buster14a/buster/pull/3914) (the identifier table's hash and growth): `all`, the `ids2` tree of [#3914's record](../tape-rad-idents-3743-2026-12-01/). Release builds for `znver5`, timed under the 9700X's lock on CPU 2, the units from the frozen bundle of [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/).

| unit | default placement, before | after | | eight placements, before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 13.23 ms | 11.12 ms | -16.0% | 13.31 ms | 11.09 ms | -16.6% |
| `raddbg_server_main.c` | 14.78 ms | 12.63 ms | -14.5% | 14.89 ms | 12.64 ms | -15.1% |
| `radbin_main.c` | 22.30 ms | 19.71 ms | -11.6% | 22.38 ms | 19.70 ms | -12.0% |
| `lnk.c` | 25.36 ms | 22.86 ms | -9.9% | 25.35 ms | 22.83 ms | -9.9% |
| `raddbg_main.c` | 80.16 ms | 68.00 ms | -15.2% | 80.00 ms | 67.83 ms | -15.2% |
| the five | 155.82 ms | 134.32 ms | -13.8% | 155.93 ms | 134.09 ms | -14.0% |
| `sqlite3.c` | 13.28 ms | 13.40 ms | +0.9% | 13.46 ms | 13.57 ms | +0.8% |

Twelve rounds at the default placement ([readings](9700x/ab-total/runs.tsv), [summed](9700x/ab-total/summary.txt)); five rounds at each of eight placements, each figure the mean of the placements' medians ([readings](9700x/sweep-total/runs.tsv), [summed](9700x/sweep-total/summary.txt)).

- User cycles over the eight placements: the five units 741.07 M to 656.30 M (-11.4%); the kernel's cycles 122.7 M to 86.7 M, `raddbg_main.c`'s 53.0 M to 36.8 M (page faults 7,568 to 4,610).
- Instructions: `raddbg_main.c` 1,487.7 M to 1,264.2 M (-15%), `metagen_main.c` 174.4 M to 149.0 M.
- Zydis alone (a unit of its two files with the RAD Debugger's flags): 134.3 M user cycles to 94.0 M (-30%), 26.0 ms to 18.1 ms. A unit of `#include <immintrin.h>` alone: 23.7 M to 17.5 M (-26%), 5.41 ms to 3.9 ms ([before](9700x/tiny-total/), [after](9700x/tiny-all/)).
- `sqlite3.c`: 162.97 M instructions to 162.70 M (-0.17%), user cycles +0.8% over the eight placements.
- **Every object is the same bytes** before and after (`objects.txt`): the five units' and `sqlite3.c`'s.
