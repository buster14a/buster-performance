# Saying -Wunused-parameter on the tape path (#4647), 2026-12-09

[buster#4647](https://github.com/buster14a/buster/issues/4647): under `-Wall -Wextra` the tape path tied the full
pipeline on musl ([tape-wextra-4250-2026-12-09](../tape-wextra-4250-2026-12-09): 1,911 against 1,910 ms), most of
musl's units leaving the -Wall variant for an unused parameter. The change compiles such a unit again by the -Wall
variant that reports (`c_tape_wr.c`), which says the warning as the full pipeline does, and `-Wshift-op-parentheses`
with it. Gates: **G1** under `-Wall -Wextra`, the tape path faster than the full pipeline on the empty unit,
`sqlite3.c`, Lua's and musl's units, under the 9700X's lock; **G2**, the plain `-c` count unmoved.

Trees: `base` is buster's main at `0b443bfd6a664a242658a6ec16259c11ab7e1b0d`; `head` is the PR's tree at
`fe028dab2622079a42e7688c7d5127cd99b1ab06` (main merged in), shipped by `git archive`; `head2` is `68f12d64`, the same
with the driver's reporting gate moved back to its condition's last term (below). Each `./build.sh --config Release`
under `exclusive.sh` (`results/builds-tail.log`). Compiles pinned to CPU 2, each step one run under the lock with
`EXCLUSIVE_OWNER=4647-claude` (`scripts/m4647.sh`, `scripts/g2b.sh`). `abrun.c` and the lists are
[tape-wall-4250-2026-12-08](../tape-wall-4250-2026-12-08)'s, with `-Wextra` added as in the -Wextra record.

## G1: holds on all four

A: `-Wall -Wextra -c` by default; B: the same with `--no-tape`; both by `head`'s compiler. Medians of 11 rounds (musl
5), `results/g1-*.txt`:

| unit | tape path, `-Wall -Wextra` | full pipeline, `-Wall -Wextra` | | before (#4250's record) |
|---|---|---|---|---|
| the empty unit | 290 us | 687 us | -57.7% | 257 / 702 us |
| `sqlite3.c` | 16.5 ms | 129.1 ms | -87.2% | 16.9 / 129.1 ms |
| Lua 5.4.8's 33 units | 37.6 ms | 127.7 ms | -70.5% | 39.8 / 130.6 ms |
| musl's 1,355 units | **1,440 ms** | 1,901 ms | **-24.2%** | 1,911 / 1,910 ms (a tie) |

musl's rounds, A against B: 1,454.0 / 1,900.4, 1,434.5 / 1,901.1, 1,443.2 / 1,905.5, 1,440.4 / 1,906.0, 1,436.5 /
1,900.7 ms. (The empty unit's rounds run 219 to 688 us at A and 490 to 5,946 us at B; its median is the noisiest.)

## G2: unmoved

`measure-compile --runs 3` of the plain `-c` of `sqlite3.c`, `base` and the head in turn, five rounds; user
instructions of the default runs, medians of 15:

| run | base | head |
|---|---|---|
| `results/g2-*` (`head`) | 170,720,516 (170,719,690 to 170,720,543) | 170,720,587 (170,720,549 to 170,720,769) |
| `results/g2b-*` (`head2`) | 170,720,527 (170,720,499 to 170,723,654) | **170,720,484** (170,720,457 to 170,721,203) |

At `head` the driver evaluated the reporting gate (`check_driver_tape_wall_reports` or `check_driver_tape_reports`)
for every compile, before the condition that needs it: +71 instructions, every round above the base's range. `head2`
makes it the condition's last term again, as before, and its count is inside the base's range. User cycles, medians:
base 70.62 M, head2 70.66 M.

## Counts (the correctness inventory's differential rows, on a cloud runner)

`test-tape --differential --tape-ceiling 0`, 0 differ in every row; units the tape path writes:

| options | `tests/` | c-testsuite | musl's `src/` |
|---|---|---|---|
| `-Wall -Wextra` | 801 (790 at base) | 179 | 1,099 (550 at base) |
| `-Wall` | | 181 | 1,190 (1,165 at base) |
| `-Wall -Wextra -Wno-unused-parameter -Wno-sign-compare` | 807 (805 at base) | | 1,190 |

(Before main's merge into the branch; with it, `tests/` has 5,888 files and `-Wall -Wextra` writes 833.)

## checks/

`cases.py` and `mk.py` generate buster's `c_tape_wall_report_test_cases.inc` (SHA-256
`74cd410dc8aa0e8e2e5b60ea9d536d4114275aaf177c96fd71925020e0e3e3e8`): each case's unit compiled by Clang 23.1.8
(Ubuntu `23.1.8~++20261201074025+07d1eed783f3`) with `-c -Wall -Wextra -I inc -isystem sys`, its standard error frozen
with the cases' directory written `$R`: `python3 -I mk.py clang > c_tape_wall_report_test_cases.inc`.
