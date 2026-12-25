# What it costs to leave no code for branches that can't run (buster#6319)

2026-12-25, Ryzen 7 9700X, under its lock. **Compiling takes 0.3% to 0.9% longer with `buster-wf-cc` and 0.5% to 0.8% with `buster-wf-opt -O2`, each corpus' mean over eight placements. Single placements go over the 1% gate: 1.0113 and 1.0134 at the slowest.** The c-testsuite's 220 files compile 2.8% faster with `buster-wf-opt`.

The change makes both drivers leave no code, data or symbol for `if (0) f();` and every other form of it. Each statement, block, condition and call now has a test whether what follows can be reached.

## The final sweeps

`wf_bench --sweep`, base `e91559581`, head `b813b8f28` (the pull request's last commit differs from it in a guide only). The tables are in [sweep-cc/report.md](sweep-cc/report.md) and [sweep-opt/report.md](sweep-opt/report.md), the binaries' hashes in each `manifest`. Means:

| corpus | `buster-wf-cc` | slowest | `buster-wf-opt -O2` | slowest |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | 1.0031 | 1.0062 | 1.0045 | 1.0101 |
| shell | 1.0065 | 1.0084 | 1.0049 | 1.0085 |
| lua33 | 1.0060 | 1.0105 | 1.0077 | 1.0112 |
| musl1336 | 1.0031 | 1.0063 | 1.0072 | 1.0134 |
| ctest220 | 1.0092 | 1.0113 | 0.9720 | 0.9802 |

3 of `buster-wf-cc`'s 40 cells are over 1%, and 6 of `buster-wf-opt`'s. All were timed twice.

## Where the time goes

No single place was found. What was tried, each with four copies of each binary, three repeats and arms in turn (`scripts/pl4.sh`):

- **The groups of tests switched off one at a time** ([tables/1-groups.txt](tables/1-groups.txt), made by `scripts/bis.py`): with all of them off (`new.all`) the time is 1.0012 on Lua, 1.0002 on shell.c and 1.0033 on sqlite3.c, so the tests are the cost, not the layout or the added code. With one group off, the time moved by 0.3% at most in the good direction, about what two equal builds differ by in a round.
- **The two best groups split further** ([tables/2-finer-groups.txt](tables/2-finer-groups.txt)): the order of the arms changed, so the differences of the first round didn't repeat.
- **Calls of `noreturn` functions through the hot path instead of cold code** ([tables/3-hot-call.txt](tables/3-hot-call.txt)): `new.hot` and `new.hot2` are one binary, `new.old` is the version before. No clear gain; it was kept because the code is simpler.
- **Moving the read-only tables by 0 to 3,712 bytes** ([tables/0-table-positions.txt](tables/0-table-positions.txt)): no effect.
- **Cycle samples by function** ([cycles/lua.txt](cycles/lua.txt), [cycles/sqlite.txt](cycles/sqlite.txt), of a head just before the last trims, `scripts/cy.sh`): +0.8% on Lua and +0.7% on sqlite3.c, as by the clock. On Lua 37% of it is in new functions and on sqlite3.c 73%, of which the largest, `wf_open_else_warm` and `wf_unreached`, take 0.17% and 0.15% of sqlite3.c's cycles; the rest is spread over many functions, most of them by less than a few standard deviations. `wf_label_named_before_cold` (0.07%) reads a table since instead of searching the tokens.
- **Memory:** the same pages of the engine are touched. A process takes one more page fault for 20 KB more machine code.

## What isn't here

The raw samples of tables 0 to 2 were overwritten by the next round; the tables are what the script printed. `last-round-raw.tar.xz` has those of table 3. Arms named `new.jumps`, `new.closers`, `new.conds`, `new.ops`, `new.noret`, `new.stmtp`, `new.decl` and `new.call` are the head with that group off; `new.clo` and `new.ops2` are `closers` and `ops` again. `new.full` is the head before a last fix of a byte store in front of a wider load (`new.now` has it).
