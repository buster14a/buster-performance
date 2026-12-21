# K-LiveDCE liveness sweep census (buster#5692, step 0)

Step 0 of [buster#5692](https://github.com/buster14a/buster/issues/5692): how many sweeps the liveness fixpoints of
`c_wavefront_opt_b2_soa.c` make, and what the sweeps after the first cost. Counts and a timing split from a
counting-only build; no engine change. 2026-12-21.

## Result

| | `sqlite3.wfir` | `lvm.wfir` | `raddbg.wfir` |
|---|---:|---:|---:|
| Functions / blocks / IR rows | 2,544 / 42,113 / 282,115 | 32 / 1,413 / 17,121 | 3,359 / 87,550 / 939,445 |
| Blocks in acyclic functions | 29.8% | 21.4% | 21.1% |
| Blocks in cyclic reducible functions | 65.8% | 78.6% | 74.1% |
| Blocks in functions with an irreducible region | 4.3% (1 function) | 0 | 4.9% (5 functions) |
| Liveness block-sweeps, all | 121,941 | 4,554 | 1,088,652 |
| ... of which after a fixpoint's first sweep | 78,689 (64.5%) | 3,146 (69.1%) | 974,943 (89.6%) |
| ... of which in reducible functions | 67,751 (55.6%) | 3,146 (69.1%) | 859,300 (78.9%) |
| Most sweeps in one fixpoint | 6 | 4 | 38 |
| Natural loops whose blocks are contiguous in the engine's RPO | 241 of 1,498 (16.1%) | 4 of 14 | 1,908 of 5,460 (34.9%) |
| Loop blocks in such loops | 11.7% | 2.2% | 9.6% |
| Time in later sweeps of reducible functions, share of K-LiveDCE (container, 3 runs) | 3.4–3.6% | 3.8–5.0% | 10.9–11.1% |
| ... as a share of the three liveness routines | 14.4–14.7% | 18.7–25.0% | 37.6–38.2% |
| Priced on the 9700X by kernel share (derived) | **0.49–0.52 M** of 14.48 M `cyc:u` | 0.02 M of 0.47 M | **5.6–5.7 M** of 51.60 M |

1. **The issue's kill criterion.** The issue priced the removable work as (block-sweeps after the first) x (4.32 M /
   all block-sweeps), which gives 2.79 M `cyc:u` on `sqlite3.wfir` (2.40 M for reducible functions alone), above its
   1.0 M threshold. That formula assumed the three liveness symbols spend their cycles sweeping. They do not: all
   sweeps together are about a third of those routines' time here, and the rest is building `gen`/`kill`, compacting
   cross-block values and, in `wf_b2_soa_live_le64`, the dead-code marking that shares the symbol. Priced by measured
   time share, the sweeps a two-pass liveness removes on `sqlite3.wfir` are 0.49–0.52 M (share of the kernel) or
   0.62–0.63 M (share of the three routines, x 4.32 M), before subtracting the second pass's own cost. **On
   `sqlite3.wfir` the idea is under the 1.0 M threshold.**
2. **raddbg is different.** Sweeps there follow loop nesting depth (depth plus one or two, as the theory of round-robin dataflow says).
   `raddbg_main.c` has functions whose natural loops nest 24, 34 and 36 deep (its scope macros are run-once `for`
   loops) and they take 25, 36 and 38 sweeps; `sqlite3.wfir` never needs more than 6. 89.6% of raddbg's block-sweeps
   come after a first sweep, and the later sweeps of reducible functions are about 11% of K-LiveDCE's time: 5.6–5.7 M
   of the 51.60 M `cyc:u` the B2 record measured, 3.8% of raddbg's 149.45 M for the three kernels.
3. **The slice form does not apply.** Under 12% of loop blocks sit in loops that are contiguous in the DFS RPO the
   engine sweeps in, so the second pass would be the per-block form (`in[b] |= loop_live[loop_of[b]]`), or would need
   an order that keeps loops together (source order, buster#5677).
4. **What stays a fixpoint.** Functions with an irreducible region hold 4.3% (`sqlite3.wfir`) and 4.9%
   (`raddbg.wfir`) of the blocks and 9.0% and 10.6% of the block-sweeps.

The functions of `raddbg.wfir` with a fixpoint of ten or more sweeps (`CENSUS_BIG` lines of `out/count_raddbg.txt`):

| Function (symbol id) | Blocks | IR rows | Loop headers | Deepest nesting | Sweeps |
|---:|---:|---:|---:|---:|---:|
| 9424 | 3,566 | 68,770 | 545 | 36 | 23–38 |
| 9398 | 2,295 | 79,861 | 238 | 34 | 36 |
| 9578 | 179 | 1,524 | 38 | 24 | 25 |
| 9549 | 1,040 | 7,544 | 164 | 21 | 23 |
| 9567 | 1,307 | 19,964 | 120 | 15 | 15–17 |
| 9563 | 254 | 3,611 | 41 | 13 | 15 |
| 9540 | 1,072 | 31,667 | 119 | 13 | 13–15 |
| 9534 | 71 | 458 | 17 | 10 | 12 |
| 9308, 9309 | 85 | 555, 589 | 21 | 10 | 11 |
| 9536 | 47 | 298 | 9 | 8 | 10 |
| 7260 | 1,982 | 19,905 | 273 | 8 | 10 |
| 8063 | 2,318 | 20,140 | 136 | 8 | 10 |
| 9459 (irreducible) | 3,298 | 125,262 | not computed | not computed | 10 |

## What was measured and where

- **Counts** (exact, machine-independent): per fixpoint, the sweeps and the blocks swept, by routine and by the
  function's class (the IR's `ACYCLIC` and `HAS_IRREDUCIBLE` flags). A "block-sweep" is one block visited in one
  sweep; `wf_b2_soa_live_zmm_strips` runs one fixpoint per strip of 512 cross-block values, so a function with
  several strips counts several. Natural loops are found from retreating edges in the engine's own RPO; in every
  listed reducible function each retreating edge's target dominates its source.
- **Timing split** (container, not the 9700X): `rdtsc` around each fixpoint's first sweep and its later sweeps, and
  around the three routines and the RPO and loop-depth calls, 20 iterations a process, three processes, pinned.
  Intel Xeon at 2.30 GHz, clang 23.1.8, `-O3 -march=native`. The two `rdtsc` reads a fixpoint adds inflate the later
  sweeps by a few percent at most.
- **9700X prices are derived, not measured**: a time share from the container multiplied by the B2 record's 9700X
  cycles (K-LiveDCE 14.48 M, 0.47 M and 51.60 M `cyc:u`; the three liveness symbols 8.98% of 48.16 M = 4.32 M on
  `sqlite3.wfir`). Two checks on carrying shares across machines: the three routines are 23.6–24.3% of K-LiveDCE
  here and 29.8% on the 9700X, which is close; RPO plus loop depth are 11.7–12.2% here and 23.8% there, which is
  not, so that row is not priced from here. Mispredicts were not measured (no `perf` in the container).
- **Not measured:** the cost of the two-pass form itself. The second pass is at most one OR per block of the cyclic
  reducible functions, whose first sweeps cost 0.39 M ticks on `sqlite3.wfir` against 0.53–0.56 M for the later
  sweeps it would replace.

`le64_mark` rows in the output are the dead-code marking rounds inside `wf_b2_soa_live_le64` (mean 2.85 rounds on
cyclic functions of `sqlite3.wfir`). They are a different fixpoint, which two-pass liveness does not replace, and
are not in the totals above.

## Inputs

The frozen dumps are not stored anywhere, so they were regenerated on the 9700X under the lock with
`wf_opt_b1_test --dump-bin` built from buster `61e506226c9f` (the B2 record's base), with the B1 record's flags:
`scripts/5692-dumps-61e506226.sh`, `logs/dumps-61e506226.log`.

| Dump | Bytes | SHA-256 | Against the B2 record |
|---|---:|---|---|
| `sqlite3.wfir` | 12,234,359 | `927570613482a702271901686b35fd6a743aedd1cf79bb71bc60840d99df9046` | identical |
| `lvm.wfir` | 679,910 | `b786830e47a633b69f4edd6be62bebc329c5de445cb051e04144278f9392c142` | identical |
| `raddbg.wfir` | 39,155,609 | `157d84fba040aef82e516694af9bdd82a51ced1084c6e07f3220e7c73938de15` | same size, functions (3,359) and rows (939,445); different hash, as the B1 and B2 records' also differ from each other |

The census build's live-instruction sinks equal the B2 record's (268,460, 16,557 and 887,302), so liveness on these
dumps is what the record measured.

Two side observations from building the dump tool at current main (`0c82cfd`,
`logs/dumps-main-0c82cfd.log`): its `sqlite3.wfir` and `lvm.wfir` have the record's sizes and row counts but other
hashes, and `raddbg_main.c` no longer produces a dump: the verifier fails on `str8_cstring_capped` ("call fixed
argument type does not match callee signature").

## Reproduce

```bash
# on the 9700X, under exclusive.sh, with wf_opt_b1_test built static for znver5 from buster 61e506226c9f
./scripts/5692-dumps-61e506226.sh
```

```bash
# anywhere with the host ISA: buster at 0c82cfdfd673, then
git apply census.patch
clang -std=c17 -O3 -march=native -DBUSTER_B2_LIVE_CENSUS -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront tools/wavefront/wf_opt_b2_test.c -o b2_census -lm
./b2_census --dump sqlite3.wfir --kernel live --iters 1 > out/count_sqlite3.txt
taskset -c 2 ./b2_census --dump sqlite3.wfir --kernel live --iters 20 | grep -v CENSUS_BIG > out/tsc_sqlite3_run1.txt
python3 scripts/analyze.py out 2299999898 > out/analysis.txt
```

The second argument of `analyze.py` is the machine's TSC rate in Hz.

## Files

- `census.patch`: the counting-only changes to `c_wavefront_opt_b2_soa.c` (compiled in with
  `-DBUSTER_B2_LIVE_CENSUS`; without the macro the file is unchanged). Not for merging.
- `out/count_*.txt`: one iteration, exact counts (`CENSUS_CLS`, `CENSUS_FIX`, `CENSUS_BIG`).
- `out/tsc_*_run{1,2,3}.txt`: 20 iterations, tick sums (`CENSUS_TSC`, and the tick columns of `CENSUS_FIX`).
- `out/analysis.txt`: `scripts/analyze.py`'s tables.
- `meta/env.txt`: hashes of the dumps and tools, compiler, machine.
