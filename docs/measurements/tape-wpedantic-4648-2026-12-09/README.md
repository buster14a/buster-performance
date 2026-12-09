# -Wpedantic and -Wformat=2 on the tape path (#4648), 2026-12-09

[buster#4648](https://github.com/buster14a/buster/issues/4648): `-Wpedantic`, `-pedantic`, `-pedantic-errors`,
`-Wformat=2` and `-Wformat-nonliteral` sent every unit to the full pipeline before the tape path read it. The change
(stacked on buster#4663, #4647's -Wall variant that reports) takes them in the -Wall variant, which leaves where the full
pipeline could print what they turn on, and says an empty unit's `-Wempty-translation-unit`. Gates: **G1** with the
options, the tape path faster than the full pipeline on the empty unit, `sqlite3.c`, Lua's and musl's units, under the
9700X's lock; **G2**, the plain `-c` count.

Trees: `base` is buster's main at `673172463451983cefd813a8b14801ec284e2d2e` (the branch point); `head`, `head2` and
`head3` are the branch's three measured states, shipped by `git archive`: `head` the first slice alone (not stacked),
`head2` stacked on #4663 with the empty unit said, `head3` (`c53d6deee906`) with the pedantic checks quiet in system
headers. Each `./build.sh --config Release` under `exclusive.sh` (`results/builds-and-fndiff.txt`). Compiles pinned to
CPU 2, each step one run under the lock, `EXCLUSIVE_OWNER=4648-claude` (`scripts/m4648*.sh`). `abrun` and the lists are
[tape-wall-4250-2026-12-08](../tape-wall-4250-2026-12-08)'s, with the options below in place of `-Wall -Wextra`.

## G1 at head3: holds on all four

A: the options and `-c` by default; B: the same with `--no-tape`; both by `head3`'s compiler. Medians of 11 rounds (musl
5), `results/g1c-*.txt`:

| unit | `-Wpedantic -Wformat=2` tape / full | | `-Wall -Wextra -Wpedantic -Wformat=2` tape / full | |
|---|---|---|---|---|
| the empty unit | 332 / 632 us | -47.5% | 251 / 346 us | -27.5% |
| `sqlite3.c` | 21.0 / 114.9 ms | -81.7% | 20.9 / 129.4 ms | -83.9% |
| Lua 5.4.8's 33 units | 44.2 / 123.1 ms | -64.1% | 44.3 / 127.5 ms | -65.2% |
| musl's 1,355 units | 681 / 1,691 ms | -59.7% | 1,452 / 1,921 ms | -24.4% |

How it got there (`results/g1-*`, `g1b-*`): at `head` the empty unit (which warns under `-Wpedantic`) and `sqlite3.c`
left the path and were slower than the full pipeline (939 / 818 us; 119.9 / 116.7 ms). The empty unit is now said by the
reporting -Wall unit; `sqlite3.c` left for a zero-length array: first an array an empty initializer completes
(`sqlite3azCompileOpt`), which neither clang nor the full pipeline calls one, then glibc's `struct file_handle`'s
`f_handle[0]` in a system header, where both are quiet.

## G2: the plain tape unit's code unchanged; the count moves by -4,651

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c`, base and head in turn, five rounds; user instructions of the
default runs, medians of 15:

| run | base | head |
|---|---|---|
| `g2-*` (`head`) | 170,720,505 (170,720,458 to 170,720,532) | 170,715,815 (170,715,782 to 170,887,387) |
| `g2b-*` (`head2`) | 170,720,498 (170,720,452 to 170,720,548) | 170,715,837 (170,715,815 to 170,718,498) |
| `g2c-*` (`head3`) | 170,720,499 (170,720,450 to 170,720,530) | **170,715,848** (170,715,821 to 170,715,877) |

User cycles, medians at head3: base 70.69 M, head 70.64 M. The plain `c_tape.c` object's functions are the base's but
its test runner's (`scripts/fnhash.sh`, per-function hashes with addresses stripped: `results/builds-and-fndiff.txt`).
Of the other units only the preprocessor's (`main_unit_frontend`) changed: `pp_warning_command` became a wrapper of
`pp_warning_command_of`, which the new entry `pp_tape_pedantic_warnings` also calls, and with it the inlining of
`pp_warning_command_read`, `pp_warning_possible`, `pp_warning_severity` and their callers. The -4,651 instructions
(-0.003%) are there.

## Counts (the correctness inventory's rows, on a cloud runner, at head3)

`test-tape --differential --tape-ceiling 0`, 0 differ in every row: `-Wpedantic -Wformat=2` tests/ 961, c-testsuite 198;
`-Wall -Wpedantic -Wformat=2` musl's `src/` 1,190 (`-Wall`'s own count); also `-pedantic` musl's `src/` 1,466,
`-Wall -Wextra -pedantic-errors` tests/ 795, `-Wall -Wextra -pedantic` tests/ 822.

## checks/

`cases.py` and `mk.py` generate buster's `c_tape_wall_report_test_cases.inc` (SHA-256
`67af482b4dbb702edd182b0cb49b4a88c0fec70ae3f4c5f5330a745b61a2ef5a`): #4647's cases
([tape-wextra-say-4647-2026-12-09](../tape-wextra-say-4647-2026-12-09/checks)) and four empty units, compiled by Clang
23.1.8 (Ubuntu `23.1.8~++20261201074025+07d1eed783f3`) with `-c -Wall -Wextra` (`-Wpedantic` too for the empty
units), their standard error frozen with the cases' directory written `$R`: `python3 -I mk.py clang`.
