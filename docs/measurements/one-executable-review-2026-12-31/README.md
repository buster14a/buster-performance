# What one engine for all C modes would add to a plain compile

Counted for a review of the plan for one `buster` executable with one Wavefront engine, on 31 December 2026. All programs are
[buster `1c5587696`](https://github.com/buster14a/buster/tree/1c55876969719d3eedacc71ac22f4bda737e7f53), built with clang 23.1.4
and the Zen 5 version's flags. The runs are from the Ryzen 7 9700X, under its lock, on CPU 2.

**These numbers show where to look. They decide no gate:** each program ran at one code placement.

## Results

From `samples-2-rotated.csv`: 24 runs of each program and file, medians in millions, and over `buster-cc`.

| Program | `sqlite3.c`: instructions | cycles, user + kernel | `shell.c`: instructions | cycles, user + kernel |
|---|---:|---:|---:|---:|
| `buster-cc` | 104.107 | 49.33 | 35.688 | 17.37 |
| `cc-v1`: a mode test at each step of the `-O0` walks | +0.71% | 0.0% | +0.61% | −0.3% |
| `cc-v2`: a position test at each store of a micro-op | +0.62% | −0.3% | +0.53% | −0.5% |
| `cc-v3`: both | +1.38% | 0.0% | +1.18% | −0.1% |
| `opt0`: `buster-opt -O0` | +4.10% | +2.6% | +3.75% | +4.7% |
| `optcc0`: the same with `buster-cc`'s compile flags | +3.43% | +1.3% | +3.16% | +2.9% |

- **The tests, which are never true, cost instructions and no cycles that these runs can see.** The middle half of the runs
  spreads over about 1% on `sqlite3.c` and 0.6% on `shell.c`, so a difference under half a percent means nothing.
- **What `buster-opt` does for every unit costs more than the 1% gate.** It also takes more page faults: 342 against 249 on
  `sqlite3.c`, and 185 against 96 on `shell.c` (`faults.txt`, `buster-cc` against `optcc0`'s program). It is linked with its own
  flags, not `buster-cc`'s, so part of both may be layout.
- All six programs wrote the same objects from both files. The two of `buster-opt -O0` were compared on `shell.c` after the first
  version of this record. The runs had no `-march`. With
  `-march=x86-64-v3` only `buster-opt` defines `__AVX2__` at `-O0`, so the drivers can then read different text.

**`samples-1-fixed-order.csv` isn't good for cycles.** The programs always ran in the same order, once each, and `buster-cc` was
both the first and the fifth. Kernel cycles were up to 19% apart by the place alone, and `cc-v1` read 2.7% more user cycles.
Neither came back in the second run, in which each program ran twice in a row, the second run counted, and the order moved on by one
each round. Instructions agree in both.

## The two walks share little text

`shared-lines.txt` has the lines of `lower_walk_expr.c` and `lower_walk_body.c` that are active in each of their inclusions in
`buster-opt`. The direct and the IR walk over expressions have 40 in common of 297 and 318, and 17 of those are more than a
brace or a bare keyword. The walks over bodies have 121 in common of 426 and 216, 66 of them more than that.

## Limits

- The tests' other side is an empty function, so `cc-v1` is the best case for a walk that really makes IR there.
- The lexer, the preprocessor and the shortcuts outside the walks have no tests.
- A profile by function was tried as well. The kernel throttled its samples, so it isn't here and nothing rests on it.

## Files

| File | |
|---|---|
| `samples-*.csv` | One count a line: file, program, round, event, count |
| `summary.txt` | `scripts/summary.py` on both, with quartiles of all cycles |
| `sha256sums.txt` | The programs and inputs. `cc-v1` to `cc-v3` come from `scripts/proto.py`, and `opt-ccflags` is `optcc0`'s program |
| `scripts/proto.py TREE w\|p\|wp` | Puts the tests into a copy of the source: `w` is `cc-v1`, `p` is `cc-v2`, `wp` is `cc-v3` |
| `scripts/mk.sh` | Builds a program, with the paths of the container it ran in. `opt-ccflags` is `opt.c` with `buster-cc`'s compile line and `buster-opt`'s link line |
| `scripts/run-1.sh`, `run-2.sh` | The two runs. The copies on the 9700X were deleted before this record was made, so these were written again from the session's log |

## `reviews/`: what the reviews of the plan turned up

Checks from the plan's later reviews ([buster#7187](https://github.com/buster14a/buster/issues/7187)), in a cloud container on 31 December. They count and
compare. No new times were taken.

| Files | |
|---|---|
| `used-engine.c`, `used-engine-unit.c`, `used-engine.txt` | An engine that changes its settings between two units, against a new one. At buster `121f20e2c` 26 of 182 pairs of settings keep a wrong `__NO_INLINE__`, `__PIC__` or `__PIE__`. With `DROP=1` none does |
| `slow-place.c`, `slow-place.txt` | Made-up times in which one place in the round is always slower: what rounds of plain, `-g1`, `-g1`, plain read, and what both orders read |
| `self-sweeps.py`, `self-sweeps.txt` | Four archived sweeps of a program against itself, 160 cells: the middle of the round and its ends differ by 0.000% ±0.038 on average |
| `macros.py`, `opts.txt`, `macros.txt` | The macros of `buster-cc` and `buster-opt` at `-O0` for each option that both take, at buster `00bf30388` |

The four sweeps are `64037b9b36656297` and `8d50b450355d9906` in `benchpress-clocks-6528-2026-12-27/controls` at `6c42cf3b2f`, and
`wavefront-b2-columns-6521-merge-2026-12-26/control` and `wavefront-volatile-access-6229-2026-12-29/sweep/buster-cc` at `b8c15cfef2`.
