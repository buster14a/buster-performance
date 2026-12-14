# The emission layout check's scalar twin against its vector check (#3454)

[#3454](https://github.com/buster14a/buster/issues/3454) lists `emission_layout_check_scalar` as a fallback "for a NULL
layout or NULL starts or ends". [#3677](https://github.com/buster14a/buster/pull/3677) ended that: the metadata check
refuses those layouts before either row validator runs, so on main `9d6a81453` no input sends the vector check to the
scalar one. What is left is the twin a caller's `scalar` flag selects (`emission_layout_check(layout, scalar)`), which
the drivers' `--scalar` reaches and the default never does. This record measures that twin, for whoever deletes it with
the flag ([#2924](https://github.com/buster14a/buster/issues/2924), phase C).

## Result

Ryzen 7 9700X, pinned clang 23.1.4, `-O3 -march=native`, CPU 2, under the host lock; vector ticks over scalar ticks per
call, valid layouts, the median of three runs of 41 samples each. `direct` calls the layout check with a constant
flag; `entry` calls `emission_metadata_check` with no events and the flag a run-time argument, as the compiler does.

| Placement | Calls | Records | direct | entry |
| --- | --- | ---: | ---: | ---: |
| room after the columns | one layout repeated | 0 | 0.903 | 1.141 |
| | | 1 | **1.110** | **1.242** |
| | | 2 | 0.777 | 0.810 |
| | | 4 | 0.460 | 0.500 |
| | | 16 | 0.142 | 0.147 |
| | | 64 | 0.122 | 0.100 |
| | | 1,024 | 0.120 | 0.095 |
| | | 18,029 | 0.121 | 0.097 |
| room after the columns | 64 layouts of n to n + 7 records in turn | 0 | 0.578 | 0.632 |
| | | 1 | 0.581 | 0.628 |
| | | 4 | 0.420 | 0.468 |
| | | 16 | 0.214 | 0.238 |
| | | 64 | 0.130 | 0.116 |
| | | 1,024 | 0.121 | 0.098 |
| | | 18,029 | 0.137 | 0.111 |
| columns end at a protected page | one layout repeated | 1 | **85.9** | **75.6** |
| | | 15 | **11.2** | **9.30** |
| | | 16 | 0.142 | 0.145 |
| | | 17 | **10.3** | **8.65** |
| | | 1,024 | 0.120 | 0.095 |

- **With room after the columns, the vector check is faster from two records up** (0.78 at 2, 0.14 at 16, 0.11 to
  0.15 from 64, `direct`), in all 101 of those sizes, and in all 103 sizes when the calls' layouts differ in length, as a
  compile's functions do (0.12 to 0.58, `direct`).
- **At one record, with one layout checked again and again, it is behind:** 5.47 ticks against 4.94 a call (1.11),
  and 1.24 through the entry. The scalar loop's exit is predicted there; with lengths that vary it mispredicts and the
  vector check takes 0.58 of its time. An empty function compiled by Tier 1 is one record (`ret`), so the size is real.
  At no records the two are the same code (`direct`: 4.10 against 3.54 to 4.10); the entry's 1.14 is the order of the
  flag's branch.
- **A tail whose columns end at a protected page costs about 400 ticks**, whatever its length: the masked load's
  inactive lanes reach the page, and the load takes an assist (`docs/coding-style.md` has the same cost at an untouched
  page, 174 ticks). A layout of a multiple of 16 records has no such tail and is unaffected (0.142 at 16). The compiler
  pays this today wherever a function's offsets end in the last 60 bytes of a page that nothing mapped or wrote after;
  the default path is the vector check already, so deleting the twin would not change it.

So the twin does not pass #2924's gate as it stands: one record repeated, and the protected-page tail. A check whose
last batch is anchored at the columns' end when its window would cross a page (the inactive lanes then lie before the
columns, in a page the columns' own first byte maps) would take the second; the first is half a tick.

## Files

- `gate.c`: the harness. It includes `emission_metadata.c` (main `9d6a81453`'s) and times both checks per record count:
  0 to 65, then 37 counts to 32,768 around the powers of two, and 18,029, the largest layout of sqlite3.c's.
- `run.sh`: the build and the three runs of both placements.
- `main-{slack,guard}-{1,2,3}.tsv`: ticks per call by placement, mode and count; `sha256.txt`: the harness binary's hash.
