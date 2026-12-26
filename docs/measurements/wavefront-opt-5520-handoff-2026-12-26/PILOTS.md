# Evidence and open questions

The candidate labels match [the handoff](README.md). The raw values here are paired experiments and pilots. The official cold compiler decisions are separate. Each comparison used CPU 2 of the 9700X under the shared lock. Other users' wait notices were removed. The [first record](https://github.com/buster14a/buster-performance/tree/bf8ba4680a744cbab3666ad3eb03b9dc5d881d21/docs/measurements/wavefront-opt-6075-branch-exits-2026-12-26) defines the six inputs and the matched Clang and GCC -O2 and -O3 references. [Hashes](time/all8.tsv) cover all eight linked layouts, with .text size in bytes. Use the original reference binaries, flags and libraries for each pair.

## Generated programs

The [frame runs](time/pick.programs.tsv) and [scope runs](time/addrs.programs.tsv) give whole-process wall time, cycles, instructions, branches and misses. For each layout take the median of four verified calls. Sum the five Lua scripts, take the geometric mean across eight layouts, and weight the six projects equally. In the following table a value above 1 is faster. The competing switch and select changes used the same frame experiment's main control. All four columns use main at `7b7c81d0a`.

| Project | M5 frame | A3 scope pilot | S4 switches | D1 select |
|---|---:|---:|---:|---:|
| SQLite speedtest1 --verify | 1.0049× | 1.0044× | 1.0055× | 1.0049× |
| Lua | 1.0012× | 1.0182× | 0.9996× | 1.0001× |
| bzip2 | 1.0023× | 0.9978× | 1.0003× | 1.0028× |
| zlib | 0.9981× | 1.0003× | 1.0034× | 0.9991× |
| radbin | 1.0334× | 1.0258× | 1.0030× | 0.9807× |
| lnk | 1.0228× | 1.0246× | 1.0021× | 1.0056× |
| Mean | 1.0104× | 1.0118× | 1.0023× | 0.9988× |

- **M5** folds frame addresses through B2 and into the emitter. At layout zero, .text dropped from 639,881 to 624,201 bytes in radbin and 1,451,289 to 1,401,497 in lnk. radbin misses rose 4.90%. The worst Lua tables layout took [14.34% longer in 16 repeats](time/frame-extra.tsv) with essentially unchanged instructions and 15.30% more cycles. The next 64 placements averaged 0.34% less time, with a worst loss of 4.27%. Keep the original result visible. The focused run is [here](time/frame-confirm.log). See the actual [main](assembly/b7b.dw2_read_form_val) and [frame](assembly/m5.dw2_read_form_val) code.
- **A3 versus A6** matters. A3 is the pilot for the scope test. A6 also avoids a duplicate prescan, conservatively handles generic selections, statement expressions and asm, and changes code in both RAD binaries. The A3 and A6 executable text matches for SQLite, Lua, bzip2 and zlib at all layouts. A5 and A6 match throughout. Measure the final six-program A6 comparison before claiming a mean. See [the scope differential](checks/scopes-a6) and [Lua assembly](assembly/a6.luaV_execute). Check register pressure too. In lvm, keeping more values in SSA can increase spills.
- **S4** joined consecutive case destinations before emitting a tree and reused the pivot flags. The result is too small to treat as a clear win. **D1** selected available integer arms early. It reduced radbin branches 4.77% yet lost at every placement as a helper became eligible for extensive inlining. Reject that tradeoff. The pointer immediate idea Q1 is also provisional.
- **J1q** used a single static table instead of initializing the Lua dispatch table on every entry. This [Lua pilot](time/label-first.relative.tsv) improved from 234.087 to 228.737 ms, 1.0234×, with 3.52% fewer instructions. Tables improved 1.0723×. Strings was essentially flat with a 6.17% loss at one placement. J6 has the same .text in all 64 program and layout pairs, with additional guards and verification. The frame allocation in `luaV_execute` fell from [0x928](assembly/ba4.luaV_execute) to [0x698](assembly/j6.luaV_execute). See [the five issue cases](checks/j6-issue6065), [late refusal tests](checks/j6-late) and [missing label diagnostic](checks/j6-bad). Use the branch for any further work. The initial prototype lacks those fixes.
- **F6** is approximately flat [across whole programs](time/f6.relative.tsv), 1.0021×. bzip2 executed 0.24% fewer instructions. Four programs did not use the transformation. The speedups below apply to the individual kernels only.

## Kernel results

At x86-64-v4 the [copy loop](assembly/f6.k_copy_u8) replaced the [per-byte loop](assembly/b7b.k_copy_u8) with a 64-byte load and store, pointer increments, and `sub rcx,64 / ja`. The tail uses `bzhi` and masked accesses. A distance under 64 bytes in the dangerous direction takes forward REP to preserve overlap semantics. The vector path also requires the operation's ISA features. See the [overlap and guard-page test](kit/guard-stream.c). Very short copies can lose to setup costs. Retain the [size series](time/size-f6.tsv).

| 4,096 calls, geometric mean of placement medians | B7b ms | F6 ms | Clang -O2 ms | GCC -O3 ms | B7b/F6 |
|---|---:|---:|---:|---:|---:|
| copy_u8 | 8.624650 | 0.112130 | 0.142561 | 0.103865 | 76.92× |
| fill_u32 | 1.967188 | 0.096062 | 0.096000 | 0.096000 | 20.48× |

[All 42 cases, all six builds and worst placements](time/f6.kernels.tsv). The [Clang](assembly/clang2.k_copy_u8) and [GCC](assembly/gcc3.k_copy_u8) code is included. This does not close the whole-program gap.

**R8** rotates loop blocks only at K-Emit. [SAXPY](assembly/r8.k_saxpy_f32) keeps scalar multiply and add with one back jump using flags from the comparison. The first jump still checks the zero-trip case. In the [three-repeat kernel experiment](time/lines.kernels.tsv), the geometric mean across 42 cases improved 1.1590× and SAXPY 1.6697×. The worst single matmul_f32 placement in that arm was 0.5153×. Whole-program and compiler qualification remain open.

The separate [64-offset experiment](time/offset10.tsv) ran the actual function bodies at each start byte, using three runs on each of four lines. R8 averaged 0.20106 ns/element for SAXPY vs 0.31422. R6 chose a different function start to avoid crossing a line. That hurt compact at its chosen placement, 0.35698 → 0.45270 ns/element. R10 inserted padding and made find slower. In the [second experiment](time/offset14.tsv) the broader R12 rotation reduced compact's 64-position mean from 0.36879 to 0.23159 and SAXPY from 0.31412 to 0.20178. R12 and R14 are the candidates to investigate. Do not select a placement rule from a single offset.

## Optimizer stage experiments

These are isolated PMU deltas. They do not predict the cold wall ratio. Each B2 measurement used three placements and a second identical base control. Positive gain in the files means fewer events. The [machine operation hashes](compiler/b2/dumps.sha256) cover SQLite, lvm and RAD. Compare byte-for-byte before accepting any speed result.

1. [K5](kit/k5.patch) searches backwards to the first definition, conflicting read or call for blocks with a single home write. The four-lane compare checks a destination and three source slots. It remaps only after the definition when later uses need a new name. The [live plus match stage](compiler/b2/k5.stats) saved 3.19% of cycles on RAD, 3.58% on SQLite and 3.72% on lvm. Misses fell. Test the same-row two-address conflict, a read in the terminator, call barriers, foreign definitions and shared values independently. Avoid K2's invalid decrement for a foreign value.
2. [W9](kit/w9.patch) routes reads through blocks with no intervening write when all predecessors lead to the same transfer. It restricts backedge demands to homes written inside the loop, then reconstructs inherited live-ins at nested headers. Keep the existing solver for ineligible graphs. The W8 census went from 120,340 to 16,409 block visits across 15 wide RAD functions. W9 stores summaries per loop. [K-LiveDCE](compiler/b2/w9.stats) saved 5.84M cycles on RAD (11.48%), 0.215M on SQLite (1.05%) and 31,377 on lvm (7.17%). SQLite incurred 2,518 more branch misses against a 760 control spread. Test that regression, loop entry invariants and phis before adoption. [Z2](compiler/b2/z2.stats) did not improve RAD beyond control variance.
3. [H7](kit/h7.patch) and [H8](kit/h8.patch) compare directly with the earlier commit from #6485. See the [paired controls](compiler/b2/b2-own-h78.log). Do not submit the stale narrow solver against today's tree without reconciling the overlap.
4. [A6's B1-only measurement](compiler/b1/a6.tsv) showed paired cycles/token of −0.026%, +0.141%, +0.123% and −0.983% for SQLite, Lua, RAD and musl respectively. There is no broad B1 cycle claim. This is separate from the official fresh-process measurements.
5. [G1](kit/g1.patch) reuses B2 classification for calls and allocas. [G2](kit/g2.patch) calculates expansion capacity four physical operations at a time and enumerates rare frame needs. [G3](kit/g3.patch) combines them. G4–G7 test alternate event handling and skip irrelevant switch and indirect-branch scans. [E1](kit/e1.patch) avoids scanning empty edge moves. [E2](kit/e2.patch) tries redirecting empty jumps and changes output. The [emit checks](compiler/emit) report the same emitted rows as main for G1–G7 and E1. Review allocation lifetime, malformed or synthetic IR, switch/indirect edges, displacement overflow and the SIMD tail before considering any of these prototypes.

See [reproduction and patch bases](REPRODUCE.md).

### Single-placement screen for the emit changes

The [six-unit pilot](compiler/emit/trial-emit3.tsv) used 16 rotating rounds of ba4, G1, G2, G3, E1 and E2 with [these commands](kit/trial-compile). G3's mean wall changes were SQLite −1.48%, shell −0.79%, lvm +0.11%, RAD −0.86%, radbin −0.62% and lnk −0.85%. SQLite retired 2.36% fewer instructions. E1 and E2 lost time in most of these comparisons. This is a reason to take G3 forward to correctness checks and the official sweep. The pilot has only one layout and lvm is one file in Lua. Do not mix it with cold project results.
