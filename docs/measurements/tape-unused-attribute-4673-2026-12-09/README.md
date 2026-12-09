# The unused attribute in the tape path's -Wall variants (#4673), 2026-12-09

[buster#4673](https://github.com/buster14a/buster/issues/4673): the -Wall variant left a unit for a name marked
`__attribute__((unused))` (a block's object or typedef, a static function or object), though clang and the full
pipeline are quiet. The change keeps the attribute in the -Wall variants (`TapeRareAttributes.unused`) for the unused
checks to read; GNU's spelling of `maybe_unused`, which clang doesn't know, now leaves every unit. Gates: **G1** with
`-Wall` (empty unit, `sqlite3.c`, Lua's and musl's units, under the 9700X's lock) and **G2** (the plain `-c` count).

Trees: `base` is buster's main at `42c667345e66e01ab78fc8e8b7ad9afbf733ddc1` (the branch point), `head` the PR's tree at
`5d5010809c528472835c1964d4e18b3c7c89d729`, shipped by `git archive`; each `./build.sh --config Release` under `exclusive.sh`
(`results/builds-tail.log`). Compiles pinned to CPU 2, each step one run under the lock (`scripts/m4673.sh`), with
[tape-wall-4250-2026-12-08](../tape-wall-4250-2026-12-08)'s `-Wall` lists and `abrun`.

## G1: holds

`-Wall -c` by default against `--no-tape -Wall -c`, head's compiler, medians of 11 rounds (musl 5), `results/g1-*.txt`:

| unit | tape path | full pipeline | |
|---|---|---|---|
| the empty unit | 367 us | 896 us | -59.0% |
| `sqlite3.c` | 17.1 ms | 127.0 ms | -86.6% |
| Lua 5.4.8's 33 units | 37.6 ms | 128.8 ms | -70.8% |
| musl's 1,355 units | 1,080 ms | 1,737 ms | -37.8% |

None of the four corpora marks a name unused, so the change adds no written unit there; the units it adds are code that
does (the issue's table; `tests/tape/wall/marked-unused.c`).

## G2: unmoved

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c`, base and head in turn, five rounds; user instructions of the
default runs, medians of 15: base 175,042,832 (175,042,768 to 175,045,996), head 175,042,839 (175,042,803 to
175,042,865).
