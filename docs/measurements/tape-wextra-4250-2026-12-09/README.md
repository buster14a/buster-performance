# -Wextra on the tape path (#4250), 2026-12-09

[buster#4250](https://github.com/buster14a/buster/issues/4250)'s third slice, in
[buster#4588](https://github.com/buster14a/buster/pull/4588) (stacked on #4586): `-Wextra` goes to the -Wall variant
with -Wextra's checks (`-Wunused-parameter`, `-Wunused-but-set-parameter`, `-Wsign-compare`). Gates: **G1**, with the
options, the tape path faster than the full pipeline on the empty unit, `sqlite3.c`, Lua's and musl's units, under the
9700X's lock; **G2**, the plain `-c` count unmoved.

Trees: `werror` at `26407f45` (#4586's head, the slice's base) and `wextra` at `490c6b76` (the slice's head), each
`./build.sh --config Release` on the 9700X (`results/build-wextra.log`; `werror`'s is
[tape-werror-4250-2026-12-09](../tape-werror-4250-2026-12-09)'s). Compiles pinned to CPU 2, each step one run under
`exclusive.sh` with `EXCLUSIVE_OWNER=4250-claude` (`scripts/wextra.sh`). `abrun.c` is
[tape-wall-4250-2026-12-08](../tape-wall-4250-2026-12-08)'s.

## G1: holds on three; musl's is a tie

A: `-Wall -Wextra -c` by default; B: the same with `--no-tape`; both by `wextra`'s compiler, that record's lists with
`-Wextra` added. Medians of 11 rounds (musl 5), `results/wextra-g1-*.txt`:

| unit | tape path, `-Wall -Wextra` | full pipeline, `-Wall -Wextra` | |
|---|---|---|---|
| the empty unit | 257 us | 702 us | -63.3% |
| `sqlite3.c` | 16.9 ms | 129.1 ms | -86.9% |
| Lua 5.4.8's 33 units | 39.8 ms | 130.6 ms | -69.5% |
| musl's 1,355 units | 1,911 ms | 1,910 ms | +0.06% |

musl's rounds, A against B: 1,915.5 / 1,930.9, 1,907.3 / 1,903.2, 1,911.1 / 1,909.9, 1,910.4 / 1,897.9, 1,926.0 /
1,916.7 ms: the tape path slower in four of five, by up to 0.7%. With -Wextra the variant writes 533 of musl's units
and leaves 822 (215 of them leave under -Wall alone; most of the rest for an unused parameter, a stub's: the full
pipeline gives -Wunused-parameter in 618 of musl's units). Each unit that leaves pays the path's attempt and then the
full pipeline, which takes what the written ones save. G1 on musl under -Wextra needs the path to say
-Wextra's warnings where it now leaves, as the reporting variant says one family's (buster#4403). Under
`-Wno-unused-parameter -Wno-sign-compare` (buster#4589) the variant writes musl's units at -Wall's count.

## G2: unmoved

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c` by `werror`'s and `wextra`'s compilers, in turn, five rounds
each (`results/wextra-g2-*`). User instructions of the default runs, median of 15: `werror` 174,195,415
(174,195,378 to 174,195,745), `wextra` 174,195,433 (174,195,388 to 174,195,461), within each other's ranges. The
plain `c_tape.c` object's functions are `werror`'s but test-tape's. (The wait4 peaks, 42,304 KiB at `werror` here
against 51,836 in tape-werror-4250-2026-12-09's runs of the same executable, and 50,428 at `wextra`, move between runs
of one executable too.)
