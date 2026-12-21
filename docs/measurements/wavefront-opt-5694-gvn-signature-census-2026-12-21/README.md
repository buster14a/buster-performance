# Random-evaluation signatures as a GVN congruence filter: census (buster#5694, step 0)

Step 0 of [buster#5694](https://github.com/buster14a/buster/issues/5694) (part of #5520, Opt-5 "pressure-aware
GVN"): on the frozen `WFIRBIN1` dumps, how many rows a hashing walk merges, how many more rows a random-evaluation
signature (eight random 64-bit values a leaf, one ZMM a row) puts beside a dominating row, how many of those pass an
exact check, and what the signature pass costs a row. Counts from a counting prototype; no engine change. 2026-12-21.

## Result

Shares are of live rows (rows reachable from a side effect, the denominator the issue's kill criterion names).

| | `sqlite3.wfir` | `lvm.wfir` | `raddbg.wfir` |
|---|---:|---:|---:|
| Functions / IR rows / live rows | 2,544 / 282,115 / 268,461 | 32 / 17,121 / 16,557 | 3,359 / 939,445 / 887,312 |
| Live pure rows, constants excluded | 98,190 (36.6%) | 7,396 (44.7%) | 282,939 (31.9%) |
| Constant rows (`iconst`, `fconst`, `symaddr`) a hashing walk merges | 36,301 (13.5%) | 4,284 (25.9%) | 211,576 (23.8%) |
| **(a)** Other rows the hashing walk on (opcode, type, immediate, operands) merges | **15,769 (5.87%)** | **1,723 (10.41%)** | **53,386 (6.02%)** |
| ... of which phis | 8 | 0 | 33 |
| Rows whose value is a constant expression (folding's, not GVN's; out of (b)) | 9,216 (3.43%) | 1,291 (7.80%) | 28,976 (3.27%) |
| **(b)** Further rows whose (signature, type) equals a dominating row's | **255 (0.095%)** | **6 (0.036%)** | **732 (0.082%)** |
| **(c)** Those of (b) that pass the exact check | **57 (0.021%)** | **4 (0.024%)** | **460 (0.052%)** |
| ... a hashing walk that orders commutative operands (and swaps compare predicates) merges them too | 13 | 0 | 6 |
| ... identities: the row equals a row it is computed from (`x+0`, `x*1`, `x<<0`, `(p-1)+1`, same-width casts) | 28 | 2 | 416 |
| ... **algebraic duplicates of an independent row** (what only the signatures find) | **16 (0.006%)** | **2 (0.012%)** | **38 (0.004%)** |
| (b) minus (c): signature equal, exact check refuses | 198 | 2 | 272 |
| **(d)** Signature pass on the 9700X, a row: instructions / cycles / mispredicts (prototype, 3 runs) | **77.6 / 37.1–37.2 / 0.58** | not run | **67.5 / 25.3–25.9 / 0.31–0.32** |
| ... the pass, `cyc:u` an iteration | 10.45–10.49 M | | 23.8–24.3 M |

1. **Kill criterion met.** (c) is 0.021% of live rows on `sqlite3.wfir` and 0.052% on `raddbg.wfir`, against the
   issue's 1% threshold on both: 48 and 19 times under it. Algebraic duplicates are not there in these corpora. **Close
   #5694; Opt-5 builds the hashing walk.**
2. **What the signatures add over a hashing walk is folding, not congruence.** Of (c), the identities (row equals one of
   its own operands' values) are peephole rules Sweep 1 folding applies anyway, and the commuted forms only need the
   hashing walk to order commutative operands, which costs nothing. What is left for signatures alone is 16 rows in
   `sqlite3.c`, 2 in `lvm.c` and 38 in `raddbg_main.c`: reassociated or distributed forms of independent rows.
3. **The hashing walk is worth building, with constants.** It merges 5.9–10.4% of live rows that are not constants,
   and on top of that 13.5–25.9% of live rows are duplicate constant rows (the B1 builder emits a row per literal use).
   How many of the latter cost anything depends on whether the backend materializes constants as immediates.
4. **3.3–7.8% of live rows are constant expressions** (`shl(iconst, iconst)`, `sext(iconst)`, `or` of constants, the
   front end's unfolded literal arithmetic). That is folding's work (Sweep 1), and the census keeps it out of (b) and
   (c). The signature pass finds them as a side effect (all eight lanes equal); so does any folder.
5. **Memory hides more than algebra does.** 9.7–12.3% of live rows are loads, and 0.9% (`sqlite3`), 2.7% (`lvm`) and
   2.3% (`raddbg`) of live rows are loads straight from an `alloca` row: values the B1 IR keeps in stack slots, which
   numbering without memory treats as distinct leaves. In the positive control a by-value `long` parameter is stored to
   a slot and reloaded at every use, which is why the planted `(a&b)&c` / `c&(a&b)` pair is not found. Those reloads
   are 150–600 times as many rows as the algebraic duplicates; how many duplicates promoting the slots, or numbering
   loads with memory (#2826 found no run time in it on Tier 1), would expose is not measured here.
6. **The signature pass would not fit Sweep 1 anyway, as prototyped.** It costs 37 cycles a row on `sqlite3.wfir`
   (10.5 M `cyc:u`, 2.6 times all of Sweep 1's 4.08 M planned at 14.5 cycles a row) for 0.006% of live rows. Its
   floor in this form is the per-row dispatch: 0.58 mispredicts a row x 25.6–35 cycles = 15–20 cycles a row, over the
   whole budget by itself, before any arithmetic. A tuned pass (rows bucketed by class so each bucket runs branch-free,
   cheaper mixing than the five `vpmullq` of a hashed row) would cost less, but the census leaves nothing to pay for it.
7. **Signature quality.** (b) minus (c) is 198, 2 and 272 rows: pairs that agree on all eight random evaluations but
   are not formally equal: `sext(a - k)` against `sext(a) - k` (they differ only on overflow), `or`/`and` of
   zero-extended narrow values with low entropy, shifts of masked values. The exact check refuses them, as the issue's
   design requires; none would be a miscompile. In the other direction, the census asserts that rows with equal exact
   forms have equal signatures: 0 violations on every dump.

## Method

`scripts/wf_gvn_sig_census.c` loads a dump with the engine's own `wf_opt_load_bin` and, per function:

- **Liveness**: rows reachable through operands from stores, calls, atomics, `va_*`, terminators and volatile rows.
  On `lvm.wfir` this gives 16,557, the B2 record's live-instruction count exactly; on `sqlite3.wfir` 268,461 against
  its 268,460; `raddbg.wfir` is a different dump (below) with 887,312 against 887,302.
- **Order**: blocks in dominator-tree preorder (`wf_opt_compute_doms`' Euler tour), rows in block order; unreachable
  blocks (110, 6 and 784 rows) are skipped.
- **(a)**: a dominator-scoped hash walk: key (opcode, type, flags without `nsw`/`nuw`/`exact`, immediate, operand value
  numbers; phis also their block), merged with the first row of equal key that dominates. Phi arguments not yet
  visited (back edges) enter by row id. A second walk with commutative operands ordered and compare predicates
  swapped gives the "commute" split of (c).
- **Signatures**, one `__m512i` per row, as the issue proposes: leaves (loads, calls, allocas, `undef`, atomics) get
  eight random values per row, parameters per index, symbols per symbol id, `iconst` its value in every lane. Rows of
  type `i8`..`i64`/`ptr` evaluate their real operation lane by lane and mask to the type: `add`, `sub`, `mul`, `neg`,
  `not`, `and`, `or`, `xor`, `ptradd`, shifts by a constant (also a constant reached through casts, as `sext(iconst)`,
  which is how B1 emits shift counts and multipliers), `trunc`/`zext`/`sext` and same-width casts. Everything else
  (compares, divisions, variable shifts, fp, `select`, phis, `i1` arithmetic) mixes opcode, type, immediate and operand
  signatures; compares mix symmetrically under operand swap with predicate swap, `fadd`/`fmul` symmetrically.
- **(b)**: a row not merged by (a), not a constant expression, whose (all eight lanes, type) equals a dominating row's.
- **Exact check (c)**: a canonical form, built in the same order. `add`/`sub`/`neg`/`not`/`mul`/`ptradd`/shift by a
  constant expand to a polynomial over atoms with coefficients mod 2^width (up to 24 terms of degree 6; beyond that
  the row is an opaque atom: 0, 0 and 2 rows); `and`/`or` flatten to operand sets and `xor` to a parity multiset;
  commutative atoms order their operands; compares are oriented with predicate swap; same-width casts are identities;
  every other row is an atom of (opcode, type, immediate, operands' canonical forms). Rows whose operands are all
  constants fold to their value. Two rows pass when their forms (a 64-bit hash of the form) and types are equal and
  one dominates the other. This is stronger than the issue's "normalized and equal" (it also distributes), so (c) is
  an upper bound for that check; #2719's pressure rule is not applied, so (c) is an upper bound for that too.
- **Identity split**: a (c) row whose matching row is reachable from it through pure operand edges (depth 8).
- (c) also counts rows that become equal only because an operand was merged by a signature (a compare and the
  `zext`/`sext` of it, in the control), which an iterated hashing walk would merge after the first; that inflates (c),
  in the direction that does not change the verdict.

**Positive control** (`control/control.c`, nine functions with planted duplicates): the census finds the
reassociated `(a+b)+c`/`a+(c+b)`, `a*b`/`b*a`, `a*4`/`a<<2`, `a*(b+c)`/`a*b+a*c`, `a<b`/`b>a` (with its `zext` and
`sext`), `(a^b)^c`/`c^(b^a)` and `int (a+1)*2`/`2*a+2`; the hashing walk merges the plain `a+b` twice; the exact check
refuses `(long)(a-1)`/`(long)a-1` (signature equal, not formally equal). The `and` pair is not found because the
parameter is reloaded from a stack slot at each use (finding 5). `control/census_control.txt`, `control/hits_control.txt`.

## (d) on the 9700X

`scripts/sig9700x.sh`, one hold under the lock (`out-9700x/sig9700x.log`, `scripts/queue.sh`): the census built
`-O3 -march=znver5 -static` (`census_znver5`, `meta/env.txt`) runs the signature pass alone (`--sig-only`, every
function's dominator preorder and row classes prepared before the timed loop) at 20 and 60 iterations under
`perf stat -e cycles:u,instructions:u,branch-misses:u,branches:u`, pinned to CPU 2, three times each; the difference
divided by 40 and by the rows in reachable blocks is one row (`scripts/analyze_9700x.py`, `out-9700x/analysis.txt`):

| | `sqlite3.wfir` (282,005 rows) | `raddbg.wfir` (938,661 rows) |
|---|---:|---:|
| Instructions a row | 77.60 | 67.47 |
| Cycles a row | 37.06–37.20 | 25.32–25.87 |
| Mispredicts a row | 0.577–0.579 | 0.311–0.322 |
| Branches a row | 8.88 | 8.19 |
| IPC | 2.09 | 2.61–2.66 |

The prototype is a per-row `switch` on the row class with one `__m512i` evaluation; it was written to count, not
tuned. The same hold also ran the census on both dumps; its output equals the container's (`out-9700x/census_*.txt`).
No other process was busy as the lock was taken (`exclusive.sh` printed none).

## Inputs

The frozen dumps are not kept anywhere (the #5692 record's were gone from the 9700X), so they were regenerated there
under the lock with `wf_opt_b1_test` built from buster `61e506226c9f` (the B2 record's base), byte-identical to the
#5692 record's tool (`e41da934...`), with the B1 record's flags: `scripts/dumps.sh`, `logs/dumps.log`.

| Dump | Bytes | SHA-256 | Against the B2 and #5692 records |
|---|---:|---|---|
| `sqlite3.wfir` | 12,234,359 | `927570613482a702271901686b35fd6a743aedd1cf79bb71bc60840d99df9046` | identical |
| `lvm.wfir` | 679,910 | `b786830e47a633b69f4edd6be62bebc329c5de445cb051e04144278f9392c142` | identical |
| `raddbg.wfir` | 39,157,766 | `8e9964815ee0cf18e45fa8ceb3199f15203ba5ebaaf6611344251e4768161b43` | same functions (3,359) and rows (939,445); size and hash differ, as every regeneration of it has so far |

## Reproduce

```bash
# on the 9700X, under exclusive.sh, with wf_opt_b1_test built static for znver5 from buster 61e506226c9f
./scripts/dumps.sh
```

```bash
# anywhere with the host ISA, from a buster checkout (built here against e5323c4bbd6e; the dump format is the same
# as at 61e506226c9f)
clang -std=c17 -O3 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc wf_gvn_sig_census.c -o census -lm
./census --dump sqlite3.wfir > out/census_sqlite3.txt
CEN_DEBUG_C=1 ./census --dump sqlite3.wfir | grep ^CHIT > out/hits_sqlite3.txt
./census --dump sqlite3.wfir --sig-only --iters 20   # the signature pass alone, for perf stat
```

`CEN_DEBUG_C` prints every (c) row with both expression trees, `CEN_DEBUG_B` every (b) row the exact check refuses.

## Files

- `scripts/wf_gvn_sig_census.c`: the census (counting prototype, not for merging). The issue suggested
  `wf_opt_bench` for it; that tool does not load `WFIRBIN1` dumps, so the census is a standalone file here.
- `scripts/dumps.sh`, `scripts/sig9700x.sh`: the two locked runs on the 9700X.
- `out/census_*.txt`: the counts (`CENSUS` lines; `CLASS` lines split live rows, (b), (c) and identities by row class).
- `out/hits_*.txt`: every (c) row with its classification and both expression trees.
- `out-9700x/`: `perf stat` of the signature pass and the 9700X's own census outputs (equal to `out/`). `queue.log`'s first
  entry (12:54:59) and two earlier waits ran an empty copy of `sig9700x.sh` (a failed copy to the host): they took
  the lock for a moment and ran nothing; the 12:57 entry is the run above.
- `control/`: the positive control's source and results.
- `meta/env.txt`: hashes of dumps and tools, compilers, machines.
