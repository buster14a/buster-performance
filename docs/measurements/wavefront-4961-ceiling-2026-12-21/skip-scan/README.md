# The scan of skipped `#if` groups looks for `#` alone (#5264)

Evidence for the buster PR that rewrites `wf_warp_inactive_if`. `main` is buster `f6e6788`; `head` is that commit with
the PR's change. Ryzen 7 9700X, CPU 2, the pinned clang 23.1.4, `-O3 -march=znver5`, every run under the host lock.

## Stage counters

`buster-wf --perf-stages`, two interleaved rounds (`stages/`): cycles M / instructions M / mispredicts K.

| | LEX, `main` | LEX, head | all stages, `main` | all stages, head | FUNC_BODY, the control |
| --- | ---: | ---: | ---: | ---: | --- |
| `sqlite3.c` | 9.62 / 18.43 / 129 | **8.65 / 17.30 / 117** | 45.77 / 104.15 / 660 | 44.72 / 103.02 / 645 | 22.14 to 22.04 / 49.57 / 379 to 376 |
| `shell.c` | 4.70 / 9.68 / 62 | **4.55 / 9.24 / 61** | 15.59 / 37.13 / 208 | 15.47 / 36.69 / 208 | 6.27 to 6.30 / 15.57 / 94 |
| `raddbg_main.c` | 26.26 / 67.51 / 226 | 26.00 / 66.53 / 230 | 151.95 / 481.73 / 1,282 | 151.89 / 480.75 / 1,285 | 55.6 to 55.9 / 164.58 / 594 to 592 |

## Cold processes

`wf_bench --pair --copies 4`: after-itself ratio of the arm's means, head to `main`, with `main`'s spread between its four
copies (`pair/*.raw.xz`, read with `../scripts/rawsum.py`). Placements are `BUSTER_WF_HOT_PAD_BYTES`.

| | 0 | 48 | 1040 |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 0.982 (0.23%) | 0.980 (0.29%) | 0.980 (0.33%) |
| `shell.c` | 0.993 (0.39%) | 0.994 (0.17%) | 0.992 (0.24%) |
| Lua, 33 units | 0.997 (0.46%) | 0.999 (0.31%) | 0.995 (0.45%) |
| `radbin_main.c` | 0.995 (0.51%) | 0.998 (0.58%) | 0.996 (0.54%) |
| `raddbg_main.c` | 1.002 (0.28%) | 0.999 (0.41%) | 0.999 (0.33%) |
| `lnk.c` | 0.999 (0.66%) | 1.001 (0.08%) | 1.001 (0.51%) |
| musl, 1,336 units | 1.002 (0.35%) | 0.998 (0.70%) | 1.001 (0.75%) |

`cold-counters.txt` has the medians of 21 alternating cold runs a corpus: user instructions fall by 1.13 M on `sqlite3.c`,
0.43 M on `shell.c`, 0.75 M on Lua, 0.97 M on `raddbg_main.c`, 0.66 M on `radbin_main.c` and 0.74 M on `lnk.c`, and rise
by 0.30 M (0.09%) on musl.

## What the scan does

Counted in the engine: `sqlite3.c` has 2,557 skips over 57,388 blocks of 64 bytes, with 9,675 `#`; 5,231 of them name a
conditional, and ruling out a comment for those reads 10,528 blocks backwards. Lua 3,579 skips, 13,052 blocks, 17,355
`#`, 6,300 candidates. musl 6,372, 16,691, 19,426, 11,444.

## Correctness

- `skipdiff.c` runs `main`'s function (`skip_old.c`) and the new one over random text made of comment delimiters, quotes,
  splices (LF and CR LF), digraphs and directives, against an exact reference (phase 2, then phase 3). Of 2,000,000 cases
  the new one is right on 99.7%, `main` on 89.4%; `main` alone is right on 1. Both miss a comment that opens behind the
  closing `#endif` and closes with a spliced `*/`, which is `wf_skip_dir_line_end_fast`'s.
- What `main` gets wrong most: a directive behind a comment on its line. `/* text */ #else` in a skipped group is not
  seen, so its arm's definitions vanish and the compile exits 0.
- The version timed above looked back to the same opener for every `#` in a long comment: 600,000 directives in one
  commented-out block ran past 12 s, which the PR's review found. The merged version settles a comment to its end once
  (11 ms). It was timed again on `sqlite3.c` (`LEX` 8.64 and 8.67 M cycles, 17.30 M instructions, as here), `shell.c`,
  musl, `raddbg_main.c` and Lua, and `../final/` times it with #5818 at three placements.
- Objects are identical on SQLite's two units and Lua's 33; `wf_gates` passes all ten gates.

Two versions were dropped on the way: folding the name test into one 8-byte compare (no fewer mispredicts, slower on
`shell.c` and Lua), and a vector filter on the byte behind the `#` (0.09 M more instructions on `sqlite3.c`, the same
mispredicts).
