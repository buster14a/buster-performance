# Warning groups and -Wno- options on the tape path (#4250), 2026-12-09

[buster#4250](https://github.com/buster14a/buster/issues/4250)'s fourth slice, in
[buster#4589](https://github.com/buster14a/buster/pull/4589) (stacked on #4588): each family the -Wall variant leaves
for is a bit of `CTapeRequest.wall_families`, turned on as the full pipeline's own policy turns its warning on, so
`-WNAME` of a group -Wall or -Wextra holds and `-Wno-NAME` go to the path. Gates: **G1**, with the options, the tape
path faster than the full pipeline on the empty unit, `sqlite3.c`, Lua's and musl's units, under the 9700X's lock;
**G2**, the plain `-c` count unmoved.

Trees: `wextra` at `490c6b76` (#4588's head, the slice's base) and `wgroups` at `457f6af5` (the slice's head), each
`./build.sh --config Release` on the 9700X (`results/build-wgroups.log`; `wextra`'s is
[tape-wextra-4250-2026-12-09](../tape-wextra-4250-2026-12-09)'s). Compiles pinned to CPU 2, each step one run under
`exclusive.sh` with `EXCLUSIVE_OWNER=4250-claude` (`scripts/wgroups.sh`, which waited for that record's runs to end).
`abrun.c` is [tape-wall-4250-2026-12-08](../tape-wall-4250-2026-12-08)'s.

## G1: holds on all four

A: `-Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -c` by default; B: the same with `--no-tape`; both by
`wgroups`' compiler, tape-wall-4250-2026-12-08's lists with those options. Medians of 11 rounds (musl 5),
`results/wgroups-g1-*.txt`:

| unit | tape path | full pipeline | |
|---|---|---|---|
| the empty unit | 212 us | 533 us | -60.2% |
| `sqlite3.c` | 17.1 ms | 127.2 ms | -86.5% |
| Lua 5.4.8's 33 units | 39.9 ms | 129.6 ms | -69.2% |
| musl's 1,355 units | 1,023 ms | 1,751 ms | -41.6% |

The tape path is faster in every round. musl's units are written at -Wall's count (1,140): the families turned off
leave nothing, where under -Wall -Wextra alone they tie (tape-wextra-4250-2026-12-09).

## G2: unmoved

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c` by `wextra`'s and `wgroups`' compilers, in turn, five
rounds each (`results/wgroups-g2-*`). User instructions of the default runs, median of 15: `wextra` 174,195,407
(174,195,379 to 174,196,416), `wgroups` 174,195,396 (174,195,365 to 174,195,413). The plain `c_tape.c` object's
functions are the base's but test-tape's.
