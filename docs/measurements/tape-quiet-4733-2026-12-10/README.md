# Default warnings the command can't print, in the tape path's plain unit (#4733), 2026-12-10

[buster#4733](https://github.com/buster14a/buster/issues/4733): under `-w`, `-Wno-everything` or a `-Wno-NAME`, the
tape path still left a unit for warnings nothing could print (`-Wconstant-conversion` first). The change names each
default warning's family at its leave (`BUSTER_C_TAPE_QUIET_*`) and keeps the unit where the full pipeline's own policy
says the command turns that family off (`CTapeRequest.quiet_families`). It also adds two checks the removed leaves had
hidden: a truth clang knows made a `_Bool`, and a condition like `n && 1` taken for its constant (`-Wreturn-type`).
Gates: **G1** with `-w` (empty unit, `sqlite3.c`, Lua's and musl's units, under the 9700X's lock) and **G2** (the plain
`-c` count).

Trees: `base` is buster's main at `10c7d0acd3a552d8ad44c48e3e8a20e0699aecb7` (the branch point). `head` is the PR at
`6cfccc09ff8add71ee0c5a2f0e7aa1491d47f279`, which G1 and the first G2 ran (`results/`, `scripts/m4733.sh`); `head2` is
the PR at `1fd2c6552b242ff8547655157ba6feb3882a08af`, after the G2 fix below, which G2 ran again (`results2/`,
`scripts/g2-4733.sh`). Each shipped by `git archive` and built `./build.sh --config Release` under `exclusive.sh`.
Compiles pinned to CPU 2, each step one run under the lock, with
[tape-wall-4250-2026-12-08](../tape-wall-4250-2026-12-08)'s lists with `-w` for `-Wall`, and `abrun`. (Two earlier
launches died with their ssh sessions, and two head2 builds with `/home` full; the runs here are systemd user units.)

## G1: holds

`-w -c` by default against `--no-tape -w -c`, head's compiler, medians of 11 rounds (musl 5), `results/g1-*.txt`:

| unit | tape path | full pipeline | |
|---|---|---|---|
| the empty unit | 314 us | 762 us | -58.7% |
| `sqlite3.c` | 15.7 ms | 102.9 ms | -84.7% |
| Lua 5.4.8's 33 units | 36.5 ms | 118.8 ms | -69.3% |
| musl's 1,355 units | 573 ms | 1,563 ms | -63.3% |

head2 changes only how two checks are reached (no unit's path), so G1 stands for it.

## G2: moved at head, unmoved at head2

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c`, base and the PR in turn, five rounds; user instructions of
the default runs, medians of 15:

- head (`results/`): base 175,048,075 (175,048,022 to 175,048,127), head 175,104,743 (175,104,715 to 175,107,587):
  **+56,668**. Two of the new checks ran on hot paths: `tape_cc_condition` read every condition's jump lists, and
  `BUSTER_TAPE_CONVERSION_SUSPECT` had a term of its own for every conversion it tests.
- head2 (`results2/`): the constant truth joins the address term's mask in `BUSTER_TAPE_CONVERSION_SUSPECT`, and
  `tape_cc_condition` reads the lists only where the condition is a constant. Base 175,047,672 (175,047,640 to
  175,047,704), head2 175,046,679 (175,046,656 to 175,047,429, and one run at 175,219,380): **-993**, unmoved.
