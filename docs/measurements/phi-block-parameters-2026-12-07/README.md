# Phis or block parameters: the joins of three corpora, and how the compiler reads them (2026-12-07)

Evidence for the evaluation the owner asked for on 2026-12-07 ("evaluate using block parameters instead of phis, or
using the best of both worlds in each context"). The conclusions are in
[buster#4409](https://github.com/buster14a/buster/issues/4409); the conversion section 2 times is
[buster#4408](https://github.com/buster14a/buster/issues/4408)'s subject.

**Nothing in this record is a 9700X measurement.** The censuses are counts of the compiler's IR. The one set of times
(`scale/`) is wall time in a cloud container, kept for its growth with N and for the function its samples name, not
for its milliseconds. No alternative layout was built.

- buster `c479787db4750c6fc962ed89d0c6101f3976ded5` (main, 2026-12-07) with `instrument/phi-census.patch`,
  `./build.sh --config Release`, the default host (`-march=native`); the executable's SHA-256 is
  `e042fa085e8fc2058b78537585673d25ac0ba1c5b7783a324d5b345dbeac0bd5`.
- Host: a Claude Code cloud container, Intel Xeon (Sapphire Rapids features) at 2.10 GHz, 4 CPUs, Linux 6.18.44,
  Ubuntu clang 23.1.6 as `build.sh` found it. One lane (`--lanes 1`).
- Inputs: the frozen corpus of `tools/ci/fetch-corpus.sh` (`sqlite3.c`, SHA-256
  `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`; musl's 1,355 units with correctness.tests'
  options for them) and Lua 5.4.8's 34 `src/*.c` (the archive's SHA-256
  `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae`) with `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`.

## 1. The census

`instrument/phi-census.patch` adds a dump to the Tier 1 driver (`c_check_tier1.c`), written when
`BUSTER_PHI_CENSUS=PATH` is set: each function's blocks with their distinct successors, and each phi with its pairs,
at two points. `promoted` is the function as SSA promotion leaves it (every function Tier 1 promotes, the inliner's
summaries among them); `final` is the function selection is about to read, after the optimizer, the inliner and the
loop passes. `instrument/census.c` reads a dump and prints one stage's table.

```sh
BUSTER_PHI_CENSUS=sqlite.dump build/compiler --tier1 --tier1-report --lanes 1 -c sqlite3.c -o sqlite.o
for f in lua-5.4.8/src/*.c; do BUSTER_PHI_CENSUS=lua.dump build/compiler --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o x.o; done
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do BUSTER_PHI_CENSUS=musl.dump build/compiler --tier1 --lanes 1 -w --target=x86_64-linux-gnu -march=znver5 -std=c99 -ffreestanding -nostdinc -D_XOPEN_SOURCE=700 -Os -I ... -c "$f" -o x.o; done
cc -O2 -o census instrument/census.c
./census final < sqlite.dump > results/census-sqlite-final.txt      # and promoted; lua; musl
```

The `sqlite3.c` compile wrote 331,883 records, as the Tier 1 sweeps design's record counts for the same options.
The dumps are in `dumps/` (xz; SHA-256 of the texts: `sqlite.dump`
`ffa8725309c132b061267c254bc32b9ecbf0f2c56085d62973e91ff80dcc8261`, `lua.dump`
`a86da750f136d6b9aed237d4024c3278e1cb4bf3637d0eb9a81040e0be172453`, `musl.dump`
`af1a4c28c9f52567cfab8fe6774c0b42d52974e65b0d95eb8569f5c367ba745c`).

P is a join's predecessors, K its phis, which is the number of values each of its edges passes. The function selection
reads (`final`):

| | `sqlite3.c` | Lua | musl |
| --- | ---: | ---: | ---: |
| functions; with a phi | 1,353; 70.5% | 646; 55.3% | 2,496; 28.8% |
| rows; blocks; distinct edges | 723,703; 63,609; 93,214 | 133,091; 12,157; 16,687 | 208,542; 21,417; 26,785 |
| blocks with two predecessors or more; of them with a phi | 19,843; 44.3% | 3,476; 50.8% | 5,526; 53.8% |
| phis; of the rows | 11,382; 1.57% | 2,097; 1.58% | 4,501; 2.16% |
| operands (pairs); a phi | 30,289; 2.66 | 5,289; 2.52 | 11,567; 2.57 |
| phi rows and pairs, of the rows' and the extra array's bytes | 3.55% | 3.41% | 4.71% |
| what one word an operand in place of two would save, of those bytes | 1.01% | 0.95% | 1.33% |
| phis of a join of two predecessors | 76.5% | 79.7% | 75.3% |
| joins of more than eight predecessors; the widest | 55 of 8,790; 156 | 11 of 1,765; 78 | 24 of 2,973; 35 |
| edges that pass a value, of the edges | 23.5% | 25.5% | 26.7% |
| values an edge that passes any | 1.38 | 1.25 | 1.62 |
| such edges that pass one value; at most two | 78.0%; 93.1% | 83.6%; 96.0% | 65.0%; 86.1% |
| the most values an edge passes | 12 | 5 | 10 |
| such edges whose source ends in `br`; in `cbr`; in `br_indirect` | 18,333; 3,572; 15 | 3,653; 587; 7 | 5,782; 1,342; 33 |
| critical ones (the source has another successor) | 16.4% | 14.0% | 19.2% |
| phis whose pairs are in ascending predecessor order | 86.8% | 89.8% | 86.6% |
| joins whose phis list their predecessors in different orders | 0 | 0 | 0 |
| operands that are constants; phis; a phi of the predecessor itself | 21.3%; 25.4%; 6.7% | 15.6%; 19.2%; 8.9% | 18.7%; 29.0%; 7.7% |
| operands defined in the predecessor itself, its phis apart | 56.3% | 69.4% | 54.4% |
| phis with exactly two distinct operands other than themselves | 86.1% | 85.3% | 85.4% |
| the sum of P·P·K over the operands (P·K) | 12.0 | 8.4 | 4.2 |

- The widest joins are the interpreters' dispatch joins: `sqlite3VdbeExec`'s (P 156, K 8, and P 104, K 6) and
  `luaV_execute`'s (P 78, K 5).
- No function's entry block has a predecessor, and no `switch` is left at selection (its tables are `br_indirect`s).
- After promotion the shapes are the same ([the `promoted` tables](results/)): `sqlite3.c` 16,785 phis and 42,540
  operands in 2,604 functions, 78.5% of the phis at joins of two, 1.31 values an edge, 94.2% of the phis with ascending
  pairs.
- The last row is what finding one edge's values costs where each phi's pairs are searched for the predecessor,
  against indexing them.

## 2. One join of N predecessors

`scale/generate.sh N` writes a function whose switch of N cases joins at one block with two phis. `--tier1` against
`--no-tape` (Tier 0 by the full pipeline), best of three wall times in the container
([join-times.tsv](scale/join-times.tsv)):

| N | `--tier1` | Tier 0 |
| ---: | ---: | ---: |
| 8,000 | 0.199 s | 0.062 s |
| 16,000 | 0.483 s | 0.129 s |
| 32,000 | 1.439 s | 0.244 s |
| 64,000 | 4.823 s | 0.507 s |

Tier 0 doubles with N; `--tier1` takes 3.0 and 3.4 times as long for twice the cases. Of 23 stacks of the 64,000
compile taken with gdb about every 0.2 s, 19 were in `tier1_emit_cfg_problem`
([join-64000-samples.txt](scale/join-64000-samples.txt)), whose conversion of the IR's pairs to operands in
predecessor order scans all of a phi's pairs for each predecessor (`tier1_emit_cfg.c`, the loop over `pair` inside the
loop over `e`).

## 3. How the code reads phi operands

`inventory/` has three lists of every production site that reads or writes a phi's operands, by file and line at the
revision above, each classed by what it does (a scan of one phi's operands, a lookup of one predecessor's value, a
sweep of one edge's values, a creation, a fix-up after a CFG edit, a dependence on the phi prefix, a use placed at the
predecessor's end, a vector step). They were made by reading, by three read-only agents of the session; the session
checked the sites the design issue cites against the source (`tier1_emit_cfg.c`'s conversion, `ir_optimize_edge`,
`ir_gvn_phi_class`, the interpreter's block entry, `tier1_certificate_emitted.c`'s edge index, `ir_thread_index`,
`ir_if_convert_incoming`), not every line. Tests and benchmarks are not listed.

- [ir-core.md](inventory/ir-core.md): the IR, its verifier, CFG and use lists, the parser, the interpreter, the
  reducer, the dataflow preparation, SSA promotion.
- [optimizer.md](inventory/optimizer.md): SCCP and the rewrite, value numbering, LICM, the inliner, SROA, unrolling,
  threading, if-conversion, switch tables, store motion, the wide and vector splits, the loop vectorizer.
- [tier1-backend.md](inventory/tier1-backend.md): selection, the allocation problem, liveness, allocation over the
  CFG, emission, scheduling, the certificates.

## Limits

- Counts and one container's wall times; no cycle count, no 9700X run, no profile of how much of a compile is spent
  on phis.
- The census reads functions Tier 1 compiles with its default passes; a function it refuses is not counted, and none
  was refused on `sqlite3.c` (`--tier1-report`: 1,353 requested and compiled).
- The alternatives the design issue weighs (operands in predecessor order, argument lists on edges) were not
  implemented, so their costs there are read off these counts and the code, not measured.
