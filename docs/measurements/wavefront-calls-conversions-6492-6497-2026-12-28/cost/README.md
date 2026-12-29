# What the checks of buster#6712 and buster#6496 cost in `buster-cc`, and where

2026-12-29, Ryzen 7 9700X, `perf record -e cycles -c 200003` on one core under the host's lock (`tools/w.sh`): each arm is a build at one placement,
with four copies of its file, and the arms take turns. A table in `tables/` has thousands of cycles a compile for each placement, then the ratio to
`main` at the same placement, then the mean. These aren't the 1% gate's numbers, which come from `wf_bench --sweep`.

## The sweeps so far

`sweep-opt/`: `buster-opt -O2`, head 95214c081, within the gate (slowest 1.0077). `sweep-cc-first/`: `buster-cc`, the same head, over it (slowest
1.0231, `sqlite3.c` 1.0151 on average).

`sweep-cc-second/`: `buster-cc`, head 8315697ea with the log of calls, over its base 43a150287. The averages are 1.0082 (`sqlite3.c`), 1.0108
(`shell.c`), 1.0056, 1.0082 and 1.0050, and the slowest placement reads 1.0147: still over.

`sweep-opt-second/`: `buster-opt -O2`, the same head and base. The averages are 1.0049, 1.0064, 1.0010, 1.0064 and 1.0028, and the slowest placement
reads 1.0133 (`musl1336`).

`sweep-cc-third/`: `buster-cc`, head c0a25edbb with the log of 128 calls and three tables out of the shared page, over its base 0c6c3389b. The averages
are 1.0081 (`sqlite3.c`), 1.0107 (`shell.c`), 1.0061, 1.0074 and 1.0044, and the slowest placement reads 1.0138: still over.

Two more tries, sampled over eight placements each (`tools/w.sh`, 24 rounds, `cycles:u`):

| change on 8315697ea | `sqlite3.c` | `shell.c` |
| --- | --- | --- |
| taken addresses found 64 tokens at a time, with masks | +0.17% | +0.16% |
| the log is read at 128 calls instead of 64 | -0.19% | -0.07% |
| the same at 224 | -0.19% | -0.10% |

The function that looks for taken addresses ran at 1.06 instructions a cycle and lost 71,000 cycles with the masks, and the compile as a whole was no
faster. #6826 has since put such a scan into `main` together with other changes.

## Which part of the change costs it

32 builds with different halves of the parts, and a regression over them: a part's price then comes from all builds, to ±0.07 to 0.12%, while one
build against another has a noise of 0.15 to 0.3% from its placement. For buster#6712, `sqlite3.c` / `shell.c`:

| Part | Price |
| --- | --- |
| Arguments of direct calls, checked at each function's end | +0.56% / +0.71% |
| Types of static initializers | +0.26% / +0.17% |
| `return` | +0.17% / +0.16% |
| Binary operators | +0.09% / +0.12% |
| Statements that are calls go to the call reader at once | -0.24% / -0.19% |
| Declarations, tiles, layout of structures, order of functions | about 0 |

For the first form of buster#6496 (`tables/w14-*.txt`): the check at `=` +0.92% / +0.94%, at compound assignments +0.44% / +0.33%, `&` +0.25% /
+0.17%, marking members +0.20% / +0.10%, prefix steps +0.18% / +0.12%.

## Why, and what helped

Both checks ran seldom and stood in code of their own: 8,000 calls and 2,800 stores in `sqlite3.c`, one for every 6,700 and 19,000 cycles. Each
time their code had left the 32 KiB instruction cache, so they took 50 and 170 cycles however they were written; vector, scalar and inline forms all
measured the same. A log that is checked for about ten functions together brought a call to about 21 cycles and halved the price of the stores.

| Run | Arms | Mean over `main`, `sqlite3.c` / `shell.c` |
| --- | --- | --- |
| `w15` | `new12`: the call log, `main` c7289836d | +0.96% / +1.16% |
| `w16` | `new16`: its vector form, `main` 03f38a67a; `j1`: with the first store log | +1.18% / +1.20%; +3.03% / +2.81% |
| `w17` | `a`: buster#6712 merged with `main` 5c83b556c; `k4`: with the store log as committed | +0.96% / +1.10%; +2.58% / +1.97% |

Two ideas that didn't help, by instructions: a filter for members that are `const` themselves saved 115,000 instructions in the loop and cost
285,000 in the walk, and following parentheses in the walk cost 450,000, since register allocation there is tight.

The samples are too large for this repository: `tables/samples.sha256` has their hashes. `tools/w.sh` makes them again from builds named `ARM-pN`.
