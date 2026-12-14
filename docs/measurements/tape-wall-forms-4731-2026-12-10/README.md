# The -Wall variant's missed forms (#4731), 2026-12-10

[buster#4731](https://github.com/buster14a/buster/issues/4731): the tape path's -Wall variant wrote units the full
pipeline prints a warning for: `-Wuninitialized` where the only write before the read is one the flow analysis drops (a
dead branch, an unevaluated operand, code after a return, a goto, a break or before a switch's first case), a `<<`
converted to `_Bool` through a call's argument or a `?:` arm (`-Wint-in-bool-context`), a plain char bit-field as a
subscript (`-Wchar-subscripts`), a parenthesized name assigned to itself (`-Wself-assign`), and a `|` of a nonzero
constant made a truth through parentheses. The change makes the variant leave for each. Gates: **G1** with `-Wall`
(empty unit, `sqlite3.c`, Lua's and musl's units, under the 9700X's lock) and **G2** (the plain `-c` count).

Trees: `base` is buster's main at `10c7d0acd3a552d8ad44c48e3e8a20e0699aecb7` (the branch point), `head` the PR's tree at
`5298b15a9dc23f46ee2995f3f245a40a02320082`, shipped by `git archive`; each `./build.sh --config Release` under
`exclusive.sh` (`results/builds-tail.log`; base's build was finished by a first launch whose ssh session ended, so its
log shows nothing left to compile). Compiles pinned to CPU 2, each step one run under the lock (`scripts/m4731.sh`),
with [tape-wall-4250-2026-12-08](../tape-wall-4250-2026-12-08)'s `-Wall` lists and `abrun`.

## G1: holds

`-Wall -c` by default against `--no-tape -Wall -c`, head's compiler, medians of 11 rounds (musl 5), `results/g1-*.txt`:

| unit | tape path | full pipeline | |
|---|---|---|---|
| the empty unit | 383 us | 885 us | -56.7% |
| `sqlite3.c` | 17.5 ms | 127.2 ms | -86.2% |
| Lua 5.4.8's 33 units | 37.9 ms | 128.9 ms | -70.6% |
| musl's 1,355 units | 1,088 ms | 1,727 ms | -37.0% |

The tape path's share of musl's units under `-Wall` is unchanged (the differential's 1,190 of 1,524 `src/` files, as
main): the one unit the stricter `-Wuninitialized` first sent away, `src/network/recvmsg.c` (its early `return` leaves
the rest to a `goto` before any case), is written again by the dead-tail rule (`tape_wall_label`).

## G2: unmoved

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c`, base and head in turn, five rounds; user instructions of
the default runs, medians of 15: base 175,043,300 (175,043,263 to 175,043,337), head 175,043,325 (175,043,295 to
175,043,352). The ranges overlap; the hooks are nothing in the plain unit.
