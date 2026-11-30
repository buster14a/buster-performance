# Value numbering with memory: held summaries and cheaper phases (#2826)

buster14a/buster#2826, main `df6b139e` (after #3773), the Ryzen 7 9700X under the lock, CPU 2. The compilers measured
there are znver5 Release builds made in a cloud container with CI's staged LLVM 23.1.4 and shipped; the container's
Xeon can't run their post-link table bake (an illegal instruction), so each `compiler.link` was baked on the 9700X
under the lock (`bake-tables`, the post-link step's own command). Cloud-container numbers (TSC ticks on a Xeon,
noisy within about 10%) are labelled as such and decide nothing about time.

## Held summaries: their pass is paid once for their call sites

The previous record's container split put 47% of the pass's ticks in the inliner's summaries of held candidates, whose
inlined copies each caller's pass reads again. `patches/experiment-held-policies-timers.patch` times the pass by
context (own compile, summary, held summary), size and phase, and skips the pass in summaries by policy:

- policy 1: every summary the unit stage holds (`CheckTier1Inline.held`);
- policy 32: only such a summary whose cost bound before the optimizer (instructions + 2 + constants + addresses +
  vector constants + rows + asm bodies + 3 × slots, which bounds `ir_inline_shape`'s cost of any optimized result) is
  within its class's cost and size limits, or an always_inline one: the inliner then holds and expands the same
  summaries as with the pass;
- a summary that skipped the pass and whose own code is made after all (over its limit, or released by the last
  pass) runs the sink and the optimizer again with the pass (`check_tier1_finish_own`).

Container, speedtest1's unit (`container/held-checks-p*.txt`, `container/function-sizes-*.txt`): of 1,656 held
checks, 1,253 summaries had a cost bound within the limit and were held; 348 were over the limit and made their own
code. Policy 1 needed 415 own-code reruns and changed 466 functions' sizes (inlining decisions moved: functions
appeared and vanished); policy 32 needed 26 and changed 79 functions by a few bytes each (net +369 of 1.53 MB), none
appearing or vanishing.

9700X, `9700x/run1/report-p*.txt` (the pass's TSC ticks over the compile) and `9700x/run2/` (`measure-compile --runs 7`,
twice, one executable `z-exp` with `--tier1-memory-policy=N`, which stands for `+memory` with policy N):

| | pass ticks | speedtest1 user cycles | instructions |
| --- | ---: | ---: | ---: |
| `--tier1` | | 3,219–3,229 M | 7,115.4 M |
| `+memory` | 39.5 M | 3,292–3,319 M | 7,205.6 M |
| policy 32 | 33.7 M | 3,295–3,332 M | 7,213.5 M |
| policy 1 | 32.4 M | | |

The pass's own ticks fall 15%, the compile's cycles don't, and its instructions rise: each caller's expansion carries
the summary's loads through its own passes and forwards them again (7,815 forwards in the compile against 4,886).
Lua's build reads the same (`9700x/run2/lua-*.txt`). `run1/st-1.txt` and `lua-1.txt` are usage errors: one
`measure-compile` takes at most four comparisons.

## Where the pass's cycles go on the 9700X

`9700x/run1/cycles-ips.txt`: `perf record -e cycles:u -c 200003` over eight `+memory` compiles of speedtest1's unit
by `z-exp`, symbolized with `scripts/agg.py` against the same binary: the pass holds 1.71% of the samples, of which
the keys' loop and its address chains about 48% (the chains' steps about 20%), the walk 21%, clear entries 17% and the
scan 6%. The single hottest instruction was the scan's `vpcompressd` to memory. A chain's step chose its operand's
column by a conditional move on what the operation said, then loaded the column, the operand and its forward: about
33 cycles a step (17 M cycles of the keys' loop over 517 K steps).

## The phases, old and new, in one executable

`patches/experiment-phase-knobs.patch` keeps #3773's phases beside the new ones, selected by policy bits: 64 the old
scan, 128 the old clear entries, 256 the old keys' loop (with its own tables and chain), 512 the old chain in the new
keys' loop; 960 all old. Every phase is `noinline` in both. Container: every setting gives the same objects for musl's
1,355 units, `sqlite3.c`, Lua's 34 and c-testsuite's subset (`scripts/equiv2.sh`), and the same `test-ir-optimize`
and `test-ir-source --passes` results.

9700X `9700x/run3/report-p*-*.txt`, the pass's ticks by phase on speedtest1's unit, three compiles each:

| Policy | total | scan | keys | clear entries | walk |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0 (new) | 34.83 M | 1.72 | 15.89 | 6.08 | 8.52 |
| 960 (old) | 39.40 M | 3.00 | 18.39 | 6.88 | 8.44 |
| 512 (old chain) | 37.99 M | 1.72 | 19.07 | 6.08 | 8.50 |
| 256 (old keys) | 37.49 M | 1.73 | 18.44 | 6.13 | 8.51 |
| 64 (old scan) | 36.09 M | 2.97 | 15.91 | 6.09 | 8.52 |
| 128 (old clear) | 35.64 M | 1.72 | 15.93 | 6.88 | 8.48 |

The new keys' loop there also replaced the family and key hash tables by a column of each root's family and a walk
of the family's keys; with the old chain it is 0.6 M ticks slower than the old tables (19.07 against 18.44), so the
final code keeps the tables and takes the new chain alone. `run3/st-*.txt` and `lua-a-*.txt` (`measure-compile --runs
7`, twice): 0 against 960 is 7–8 M cycles of speedtest1's compile and 17 M instructions, but the single phases differ
by less than the runs' spread in cycles; their instructions are exact (old scan +3.5 M, old clear +2.1 M, old keys
+11.5 M, old chain +17.0 M).

A leaner walk (the epochs in scalars, a load's forward written through its record) took the same ticks in the
container (9.88 M against 9.78 M) and was dropped.

## The PR's build against main's

`9700x/run4/` (`scripts/run4.sh`): `measure-compile --runs 11`, three rounds, `z-prod` (the PR) with and without
`--tier1-passes=+memory`, `z-base` (main) likewise. Means of the rounds' means, user cycles:

| | speedtest1 `--tier1` | `+memory` | the pass | Lua's build `--tier1` | `+memory` | the pass |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| main | 3,185.1 M | 3,256.2 M | +71.1 M (2.23%) | 914.6 M | 929.4 M | +14.8 M (1.62%) |
| PR | 3,186.4 M | 3,252.0 M | +65.6 M (2.06%) | 913.4 M | 927.0 M | +13.6 M (1.49%) |

Instructions: speedtest1 `+memory` 7,184.1 M against 7,195.5 M, `--tier1` 7,110.0 M against 7,109.9 M.

## Same output, tests and mutations

`container/equivalence.txt`: main's native Release build and the PR's compile musl's 1,355 units, `sqlite3.c`,
Lua's 34 sources and c-testsuite's 220-unit subset with `--tier1 --tier1-passes=+memory` to identical objects, and
speedtest1's unit with `+memory` and `sqlite3.c` with `+all`. `test-ir-optimize` passes (388,303 checks with the PR's
two new fixtures), and `test-ir-source --passes` on `sqlite3.c` gives the same `memory` and `tier1-memory` rows.
`container/mutations-final.txt` (`scripts/mutate2.sh`): each mutation of the new code in turn; two survived
(`chain-no-forward`, `scan-unreachable`), and the PR's fixtures `memory-identities` and `memory-unreachable` catch both
(`container/mutations-after-fixtures.txt`). `scan-observable` only disables an early exit and survives by design.

## Files

- `scripts/`: the container's tools (`st.sh`, `lua.sh`, `equiv2.sh`, `fdiff.sh`, `summ.sh`, `agg.py`, `mutate*.sh`)
  and the 9700X runs (`run1.sh` to `run4.sh`, `start3.sh`).
- `patches/`: the two experiments and the PR's diff.
- `9700x/`: every run's reports and logs; `container/`: the container's reports, traces, function-size diffs and
  object hashes.
