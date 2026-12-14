# -Werror and the severity options on the tape path (#4250), 2026-12-09

[buster#4250](https://github.com/buster14a/buster/issues/4250)'s second slice, in
[buster#4586](https://github.com/buster14a/buster/pull/4586) (stacked on #4577): `-Werror`, `-Wno-error`,
`-Wno-error=` of a known group and `-Werror=` of a group -Wall holds (beside -Wall) leave the tape path its units.
Gates: **G1**, with the option, the tape path faster than the full pipeline on the empty unit, `sqlite3.c`, Lua's and
musl's units, under the 9700X's lock; **G2**, the plain `-c` count unmoved.

Trees: `head` at `7e70c86d` (#4577's head, the slice's base but for a docs commit), `werror` at `26407f45` (the
slice's head), each `./build.sh --config Release` on the 9700X (`results/build-werror*.log`; `head` is
[tape-wall-4250-2026-12-08](../tape-wall-4250-2026-12-08)'s build). Compiles pinned to CPU 2, each step one run under
`exclusive.sh` with `EXCLUSIVE_OWNER=4250-claude`. `abrun.c` is that record's (#3817's).

## G1: holds on all four

A: `-Wall -Werror -c` by default; B: the same with `--no-tape`; both by `werror`'s compiler, the lists of
tape-wall-4250-2026-12-08 with `-Werror` added. Medians of 11 rounds (musl 5), `scripts/werror2.sh`,
`results/werror2-g1-*.txt`:

| unit | tape path, `-Wall -Werror` | full pipeline, `-Wall -Werror` | |
|---|---|---|---|
| the empty unit | 179 us | 355 us | -49.6% |
| `sqlite3.c` | 17.3 ms | 127.2 ms | -86.4% |
| Lua 5.4.8's 33 units | 39.7 ms | 129.1 ms | -69.3% |
| musl's 1,092 units that compile with `-Wall -Werror` | 444 ms | 1,253 ms | -64.5% |

The first run (`scripts/werror.sh`, `results/werror-g1-*.txt`) gave the same for the first three (171 / 373 us,
16.8 / 127.9 ms, 39.3 / 127.5 ms), and stopped at musl: `-Werror` makes -Wall's warnings errors, a compile that fails
stops abrun's round, and musl has units with -Wall's warnings. The second cut musl's lists to the 1,092 units whose B
compile exits 0, found in one untimed run under the lock (`scripts/filter.sh`, `results/musl-ok-lines.txt`: their
line numbers in the 1,355-unit lists).

## G2: the code unmoved; the binary's layout moved

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c` by `head`'s and `werror`'s compilers, in turn, five rounds
each, twice (`results/werror-g2-*`, `results/werror2-g2-*`). The second run's default runs, 15 a tree:

| | user instructions (median, range) | wait4 peak | minor faults |
|---|---|---|---|
| `head` | 174,194,136 (174,194,079 to 174,194,182) | 42,288-42,300 KiB | 1,053-1,056 |
| `werror` | 174,195,392 (174,195,359 to 174,195,430) | 51,836-51,844 KiB | 1,046-1,049 |

The first run's medians: 174,194,172 and 174,195,406. So +1,256 user instructions (+0.0007%), 9.5 MB more peak
memory and 7 fewer faults, every round. The slice changes no code a plain `-c` runs: CI's instrumented count
(`compile-count.sh`, front-end counters, on #4586's run) is 24,412,503 at the base and 24,412,502 at the change, and
the plain `c_tape.c` object's functions are the base's but test-tape's. The executable's layout moved: `.text` grew
1,792 bytes (test-tape's new case, the classifier), and the 228 MB `.bss` that follows starts 4,096 bytes later
(`results/sections.txt`), which moves its 2 MB huge-page boundaries: likely more of it mapped in huge pages, so fewer
faults and a larger peak. The extra user instructions are likely of that layout too (not counted by the instrumented
build, which has its own); this record doesn't show where they are.
