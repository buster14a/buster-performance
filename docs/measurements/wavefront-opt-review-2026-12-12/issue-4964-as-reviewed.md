Tracking issue for **Wavefront-Opt**: a new stratified, data-parallel optimizing path built directly onto the Wavefront engine (`origin/wavefront-engine`, `#4961`) to reach Zen 5's single-thread optimizing throughput ceiling while achieving code quality far beyond `clang`/`LLVM` (`-O3 -march=znver5`)—including **10×–100×** speedups on every workload class where LLVM's phase-ordered scalar architecture falls off a cliff.

It is a design and tracker: the session that wrote it builds nothing. A session that takes a milestone claims it in a comment here first (`AGENTS.md`, "Issue ownership").

**Relationship to `#4961` and `#4336`–`#4340`:**
- The Wavefront engine (`#4961`, `origin/wavefront-engine` at `4c2484d6b`) is expected to substitute for the Tape path (`#3743`). Wavefront-Opt forks **directly after `#4961`'s C1 record stream** inside `WfEngine`, sharing 100% of Wavefront's front end, Zone 0/1/2 huge-page slab, `WfBind`/`WfType`/`WfStructInfo`/`WfArrayInfo`/`WfFnSig`, deferred `static inline` buffer (`inl_def`), and vectorized ELF64 writer—**with zero `Tier0Function` stack-machine bounce and zero second front end**.
- It **subsumes and upgrades `#4336`–`#4340` (Tier 1 Sweeps)**: retaining the empirical breakthroughs proven in `#4410`/`#4471` (`tier1_sweep.c`'s demand-driven loop headers, lazy stores, `entry_saved_mask`, real-interval slot coloring, `#4409` inline 2-pred phis & edge ordinals, native 128-bit pairs, inline small `memcpy`), while replacing `#4336`'s scalar per-function `switch` sweeps with **multi-function branchless tile batching** (for Zen 5 single-thread throughput) and adding **five SIMD-accelerated Stratum 2 super-optimization engines** (to surpass `clang -O3` well beyond `#4336`'s `±5%` parity target).

---

## 1. Honest Physics First: Hardware Ceilings vs. Where 10×–100× Over Clang/LLVM Is Real

Every target is grounded in Ryzen 7 9700X (Zen 5) hardware limits: ~5.45–5.5 GHz single-thread, 8-wide dispatch, 448-entry ROB, 6 int ALU / 3 AGU, 4×512-bit SIMD/FP pipes (2×512b FMA, 4×512b int ALU), 3×512b load / 2×512b store, 48 KB L1D / 1 MB L2 / 32 MB L3, 32 KB L1I / 6K-entry op-cache, 2 taken branches/cycle, 14–32.5 cycles per mispredicted branch (`docs/tape-supply.md`, `docs/x86-zen5.md`).

| Regime | Concrete C Workloads | Why `clang -O3 -march=znver5` Leaves Massive Headroom | Zen 5 Hardware Ceiling | Achievable Gain Over `clang -O3` |
|---|---|---|---|---|
| **1. Non-affine / branchy / scan / compact / bit-level data-parallel loops** | Stream filtering (`if (c) out[k++] = x`), early-exit/UTF-8/JSON/delimiter scans, prefix sums (`a[i] = a[i-1] + x[i]`), table CRC (`table_crc`), bit-reversal, small constant LUTs, small sorts (`N ≤ 64`) | LLVM's affine vectorizer refuses them; scalar loops pay 15–32 cyc Zen 5 branch misses and 1 elem/iter instead of 16–64 lanes | 64B/cycle AVX-512 (`vpcompress`, `vpermi2b`, `vgf2p8affineqb`, `vpclmulqdq`, `vpconflictd`, `vpternlogd`, ZMM prefix & bitonic networks) | **10× – 80×** *(1–2 orders of magnitude)* |
| **2. Multi-dimensional loop nests & cache-hierarchy kernels** | Naive GEMM (`matmul_f32`/`f64`), 2D/3D stencils, matrix transpose, convolutions, DP | Polly is off; clang thrashes L1/L2 (~2–5 GFLOP/s on 1024² GEMM) and lacks register-blocked ZMM micro-kernels | **352 GFLOP/s FP32 / 176 GFLOP/s FP64** single-core ZMM FMA + L1/L2/L3 tiled panel packing | **10× – 120×** *(1–2 orders of magnitude, bit-exact IEEE-754)* |
| **3. Closed-world data layout & whole-program specialization** | Internal AoS arrays, generic callbacks/comparators/vtables, constant config structs (`sqlite3Config`), interpreter dispatchers | Per-TU compilation freezes AoS layouts (4×–16× wasted cache BW) and indirect calls | Closed-world AoS→SoA & hot-cold struct splitting, polyvariant cloning/specialization, devirtualization | **3× – 30×** |
| **4. Bit-twiddling, algebraic & hot micro-kernels** | Hashing, compression, lexing/parsing, crypto, integer/vector bit cones, constant-trip recurrences | Phase-ordered `InstCombine` destroys multi-step patterns; misses `vpternlogd`/`vgf2p8affineqb` & exact Zen 5 port balance | Flat L1 e-graph equality saturation + `x86_zen5.c`-exact cost extraction + coupled exact hot-loop solver | **2× – 25×** |
| **5. Pointer-chasing & already-bandwidth-saturated scalar code** | `speedtest1` (SQLite B-trees), `Lua 5.4.8` (`luaV_execute`), already-saturated `saxpy` | Already 3.0–4.5 IPC or L2/L3/DRAM latency-bound; external ABI/aliasing forbids arbitrary data-structure rewrites | Bound by L2/L3 miss latency, DRAM BW, Zen 5 8-wide dispatch & 2 taken-branches/cycle | **1.15× – 1.8×** *(whole-program; 10×–100× is physically impossible without changing ABI/algorithm)* |

This repository already proved an early instance of Regime 1: on `count_eq_u8` (`docs/tier1-loop-vectorization.md`), `buster`'s `kmovq + popcnt` mask-counting runs **5.3× faster** (`0.19×` time) than `clang -O2 -march=znver5`. Wavefront-Opt turns that principle into a systematic architecture across Regimes 1–5.

**Why LLVM loses on *both* compile throughput and extreme code quality simultaneously:** LLVM executes ~100 pointer-chasing, scalar, branch-heavy heuristic passes uniformly over 100% of the program—burning ~95% of compile time on cold glue/error/init code while remaining too slow and phase-ordered to apply e-graphs, polyhedral tiling, non-affine SIMD synthesis, or coupled exact lowering to the **hot 2–5% of code** where >95% of runtime cycles live.

---

## 2. Architecture: One Front End (`WfEngine` A1–C1), Three-Stratum Stratified Optimizer

```text
Shared Wavefront v3 Front End (#4961 A1–C1; c_wavefront_*.c):
  Source bytes (MAP_POPULATE in eng->src_arena)
    -> A1–A5: 64B AVX-512 lex / skip / flat macro plans / Dual-Direct T0+T1+L2 interner (WfTile)
    -> B1–B2: 64-wide structural bitmasks (semi_mask, amp_mask, rbrace_b0_mask, 0.05 ms)
              + file scope (WfBind[], WfStructInfo[], WfStructField[], WfArrayInfo[], WfFnSig[])
    -> B3/B3b: local bindings + 64-wide pre-classifier (cls[])
    -> C1:    flat 8-byte evaluation-order record stream (WfRec[N] + parent[] + extent[])
              preserving IF/ELSE/LOOP/FOR_STEP/END/CASE/SWITCH/RETURN/GOTO/MID,
              plus INDEX (multidim subscript) and MEMBER (struct_id, field_id)

Fork after C1:
  ├─ [-O0]  Wavefront v3 Fast Backend (#4961 C2 -> C3 -> C4 -> D1 wf_encode_flush)
  │
  └─ [-O2/-O3/-Omax]  WAVEFRONT-OPT (inside WfEngine's Zone 0/1/2 slab)
        Phase 1 (tile-locked, per 32K-token WfTile; tokens discarded per tile):
          C1 WfRec[] + WfTile.amp_mask + WfBind[] + WfStructInfo[]
            -> Folded SSA WfOptFn (Zone 1, ~12–16 B/row) + 32B WfOptFnSummary
            (tiny-unit bypass: <=1 non-trivial func / 0 internal calls skips Phase 2!)
        Phase 2 (unit-scoped IPA + stratified L2-resident batches):
          Unit IPA (1 Tarjan SCC pass, ~1.5 M cyc on sqlite3.c):
            readonly/argmemonly/nocapture/writes_global summaries,
            closed-world struct_id escape bits, context-sensitive inline/specialization bits,
            ExtTSP .text.hot / .text.warm / .text.cold function order
          ├─ STRATUM 0 (~70% acyclic/cold funcs, .text.wf_hot_opt <= 20 KB):
          │    16–64 funcs batched in L2; branchless table-driven match + deferred rare buckets
          │    + ZMM-resident Belady alloc + 4-wide lockstep Opt-T4
          ├─ STRATUM 1 (~25% structured-loop / dispatch funcs, .text.wf_warm_opt):
          │    Stratum 0 + loop rotate/LICM/LSR + demand-driven headers + dispatch slot residency
          │    + 4x-interleaved AVX-512 vectorize + cold-stub tail sinking + 64B alignment
          └─ STRATUM 2 (top ~2–5% hot loops/nests/kernels, budgeted; .text.wf_deep_opt):
               [Engine A] 48 KB L1-resident SIMD E-Graph Superoptimizer
               [Engine B] Non-Affine & Algorithmic AVX-512 Vectorizer
               [Engine C] Bounded Zen 5 Polyhedral Loop-Nest & Micro-Kernel Engine
               [Engine D] Closed-World AoS->SoA, Specialization & Interpreter Pinning
               [Engine E] Coupled Exact Zen 5 Hot-Loop Solver + Hazard Guard
        Unified Stage 5 Encoding & ELF64:
          128-op 16-wide wf_encode_flush (1 vpermi2b) + WF_MOP_EVEX_SPLICE (x86_64_encoder.c)
            -> in-place eng->elf_out + 64 (ExtTSP order) -> writev ELF64
```

### Why Forking After `#4961` C1 Beats `Tier0Function` on Both Speed and Quality

1. **Structured loops stay explicit.** C1 emits `LOOP` / `FOR_STEP` / `END` with `extent[]`. For the `99.8%` of functions without irregular `GOTO`-into-loop edges, Wavefront-Opt never builds a CFG/dominator tree just to rediscover natural loops.
2. **Multidimensional subscripts and struct fields stay intact.** `WfType` (`c_wavefront_base.h:269–282`) packs `struct_id` (`[8:20]`) and `arr_id` (`[8:18]`) into 24 bits alongside `WfMemberCache` (`(sid << 16) | fid`). Keeping `INDEX` and `MEMBER` intact in C1 lets Engine C extract exact affine matrices and Engine D track per-`struct_id` field accesses and escapes without reverse-engineering flattened `ptrtoint + PTR_ADD + inttoptr` chains.
3. **Address-taken locals are already solved in AVX-512.** `WfTile.amp_mask` marks every unary `&` 64 tokens at a time in Stage 3 (`0.05 ms`). Locals outside `amp_mask` enter Phase 1 directly as register SSA (zero `alloca` → `mem2reg` round-trip).
4. **~41% fewer input records than `Tier0Function`.** Eliminates `CONST`/`LOCAL`/`DISCARD` stack-machine traffic.
5. **Direct reuse of `<immintrin.h>` vector plumbing.** `WfStructInfo.is_vector` / `vec_elem_ty` (`c_wavefront_base.h:928–929`) already exist and extend cleanly to first-class 16/32/64B vectors and `m8..m64` opmasks so explicit SIMD intrinsics and auto-vectorized loops share one IR and one EVEX emitter.

---

## 3. Concrete `WfEngine` Integration: Memory Zones, L1I Sections & Core Data Structures

### 3.1 Slab Zones & Section Isolation (`c_wavefront_base.h` / `c_wavefront.c`)

- **Zone 0 (`eng->hot_slab`, 1 × 2 MB `MADV_HUGEPAGE`, 1 page fault):** Add Wavefront-Opt's baked L1 LUTs (`T_opt_fold`, `T_opt_match`, compact 256-entry `x86_zen5` cost bank — ~32 KB total) and persistent generation-stamped `WfOptWork` working set (zero per-function `arena_reserve`, zero `memset`).
- **Zone 1 (2 MB `MADV_HUGEPAGE` sequential streams):** `WfOptUnit` compact SoA row columns (~12–16 B/row × ~350K–450K live rows = **~5–7 MB for all of `sqlite3.c`**, fitting in Zen 5's 32 MB L3 while each build/codegen batch stays in 1 MB L2) alongside `eng->elf_out`.
- **Zone 2 (4 KB `MADV_NOHUGEPAGE` sparse):** Stratum 2 scratch (48 KB e-graph, polyhedral matrices, closed-world escape tables, coupled loop solver). Functions never entering Stratum 2 touch **zero** Zone-2 pages (zero `clear_page_erms`).
- **L1I code placement:**
  - `BUSTER_WF_HOT_OPT` (`section(".text.wf_hot_opt"), aligned(4096)`): **≤ 20 KB** for Stratum 0 (matching Wavefront Phase D's `18.2 KB` `.text.wf_hot_be`).
  - `BUSTER_WF_WARM_OPT` (`section(".text.wf_warm_opt"), preserve_most`): Stratum 1 loop/dispatch passes.
  - `BUSTER_WF_DEEP_OPT` (`section(".text.wf_deep_opt"), cold, preserve_most`): Stratum 2 Engines A–E and `--verify` strict-IR exporter.

### 3.2 Core C Data Structures (Zen 5 SoA + Packed Hot Sidecar, Zero `vpgatherdd`)

```c
// Packed 16 B core SSA row split into AVX-512 SoA columns inside WfOptUnit (Zone 1).
// op <= 127 so a single vpermi2b (1 uop on Zen 5) classifies 64 rows at once.
// #4409 inline 2-predecessor phis (77–80% of all phis) store val0, val1 directly in a[], b[].
typedef struct WfOptColumns WfOptColumns;
struct WfOptColumns
{
    uint8_t*  op;         // 64-lane vpermi2b classifiable opcode (0..127)
    uint8_t*  type;       // WfOptType (scalar i1..i64, i128_pair, f32/f64/f80, ptr, v16/v32/v64, m8..m64)
    uint8_t*  flags;      // PURE | OBSERVABLE | COMMUTE | REMAT | TOMBSTONE | SPILL_FOLD | HAS_FORM
    uint8_t*  inv_depth;  // transitive loop-invariance depth computed at construction (~2 instrs/row)
    uint32_t* a;          // operand 0 (or 2-pred phi val0, or const/sym/slot/extra index)
    uint32_t* b;          // operand 1 (or 2-pred phi val1, or pred count / block target)
    uint32_t* c;          // operand 2 / predicate / target2 / sidecar index
    uint32_t* uses;       // incremental use count (eliminates IrUses CSR build in Stratum 0/1)
};

// Sparse sidecars allocated ONLY when flags bit is set:
typedef struct WfPtrForm WfPtrForm;
struct WfPtrForm
{
    uint32_t root;        // base SSA value, slot, or global sym
    uint32_t index;       // optional index SSA value (NONE if absent)
    int32_t  disp;        // folded byte displacement
    uint16_t struct_id;   // preserved C struct_id (0 if untyped) for Engine D AoS->SoA
    uint8_t  scale_log2;  // 0..3
    uint8_t  arr_dim;     // preserved C array rank / field_id hook for Engine C
};

// 32-byte per-function IPA & stratification summary populated during Phase 1 (2/cache line).
typedef struct WfOptFnSummary WfOptFnSummary;
struct WfOptFnSummary
{
    uint32_t row_start;
    uint32_t row_count;
    uint32_t block_start;
    uint16_t block_count;
    uint16_t call_count;
    uint32_t call_slice_off;   // slice into unit call_targets[]
    uint32_t sym_idx;          // ELF symbol index in eng->syms[]
    uint16_t body_cost;        // non-leaf cost for context-sensitive inlining
    uint8_t  max_loop_depth;
    uint8_t  stratum;          // 0 = acyclic fast, 1 = loop/dispatch, 2 = hyper-opt candidate
    uint32_t ipa_flags;        // READONLY | ARGMEMONLY | NOCAPTURE | HAS_DISPATCH | HAS_LUT | HAS_COND_STORE | ...
};
_Static_assert(sizeof(WfOptFnSummary) == 32u, "WfOptFnSummary must pack 2 per 64B cache line");

// Register-resident ZMM Belady allocator state (Stratum 0/1 forward sweep, 0 scalar bit loops):
typedef struct WfRegState WfRegState;
struct WfRegState
{
    __m512i  gpr_next_use;     // 16 x u32: (loop_weighted_next_use << 2) | saved_tier
    __m512i  gpr_owner;        // 16 x u32: SSA row ID currently held in each GPR
    __m512i  vec_next_use[2];  // 32 x u32: zmm0..zmm31 (zmm16..31 preferred per #3826)
    __m512i  vec_owner[2];     // 32 x u32
    uint16_t gpr_held;
    uint16_t gpr_pinned;
    uint32_t vec_held;
    uint32_t vec_pinned;
    uint8_t  mask_held;        // k1..k7 (k0 scratch per #179)
    uint64_t saved_mask;       // 1 bit per register holder already written to spill slot (replaces stored_in matrix!)
};
```

**Zen 5 Host Rules Enforced Everywhere (`docs/coding-style.md`):**
- **Zero `vpgatherdd` / `vpscatterdd` in hot loops** (64 / 88 uops on Zen 5). Operand lookups over the recent 128-row window use 1-uop in-register `vpermi2b`/`vpermd`; distant operands (~10%) compress into registers (`vpcompressd`, 2 uops) for a tight scalar loop.
- **Zero memory-form `vpcompress*`** (8 uops) and **zero store-forwarding traps**: never reload narrower/wider slices or partial masked stores immediately after writing; align scratch/tile arrays to 64 B and write full vectors.
- **Branchless 16-lane victim eviction** in 3 instructions: `_mm512_mask_reduce_max_epu32` + `_mm512_mask_cmpeq_epu32_mask` + `_tzcnt_u32`.

---

## 4. The Three Optimization Strata & Five Beyond-LLVM Engines

### Stratum 0 — Branchless Acyclic Fast-Opt (~70% of functions; ≤ 20 KB `.text.wf_hot_opt`)
- **Cost target:** **18–35 cycles/row** (≥ 50% Zen 5 dispatch retirement, ≤ 0.08 mispredicts/row).
- **Passes (fused 2-sweep L1-resident + 4-wide lockstep `Opt-T4` across 16–64 batched functions):**
  - **Forward build (Phase 1):** `amp_mask` direct register-SSA (single-def fast path for ~80% of locals + sound Tier-2 `last_write_block` Braun SSA for multi-def), construction-time constant/identity/known-bits folding, `WfPtrForm` folding, native `(lo, hi)` 128-bit pairs (`#1344`, zero 2×8B→16B forwarding stalls), inline small `memcpy`/`memset`/`memcmp` (`≤ 64 B` / `≤ 128 B` AVX-512, `#1373`), dominance-scoped GVN, `#2826` last-barrier load forwarding (`same`), TCO, smart switches (bitmask/LUT/binary-tree/jump-table), context-sensitive replay inlining (single-site, `always_inline`, constant-arg/private-ptr bonus, cold/error throttle).
  - **Backward + Forward lowering (Phase 2):** One-pass DCE + private-slot DSE, branchless baked-table depth-1/2 Zen 5 matcher (BMI1/BMI2 `shlx/shrx/sarx/andn/blsr/blsi/mulx`, RMW memory ops, ALU flag fusion, `#2829` FP/convert memory folds, `[rsp+disp8]` spill folding) with rare ops compressed into homogeneous deferred buckets, ZMM-resident Belady allocation, real-interval frame coloring with hot-slot `disp8` ordering.

### Stratum 1 — Structured Loop & Dispatch Opt (~25% of functions; `.text.wf_warm_opt`)
- **Cost target:** **60–120 cycles/row** (zero cost on ~70% acyclic functions).
- **Adds:** Loop rotation (`if (guard) do { ... } while (cond);` for `dec/add + jcc` macro-fusion), transitive pressure-aware LICM (including invariant loads in write-free loops), LSR + IV increment sinking (`#2592`), demand-driven loop headers (`loop_reads`, `loop_peak_pressure`, dispatch-loop slot residency solving `sqlite3VdbeExec` & `#3893`), fast 4×-accumulator-interleaved AVX-512 loop vectorization (closing the 2.1×–2.8× reduction gap on `#2743`), cold-stub tail sinking, and 64-byte loop/dispatch alignment (`#3909`).

### Stratum 2 — Zen 5 Hyper-Opt Engine (Top ~2–5% Hot Loops/Nests/Kernels; Budgeted, `.text.wf_deep_opt`)

Triggered automatically on prescan-flagged high-potential regions (nested loops, non-affine/early-exit/conditional-append/recurrence loops, bit/LUT loops, large dispatchers, closed-world AoS consumers) under a per-kernel host cycle budget (default `200K–2M` cycles = `0.04–0.4 ms/kernel`, configurable via `--hyper-opt=budget|aggressive|exhaustive` or PGO profile). All five engines are original pure C + AVX-512 with zero external libraries:

#### Engine A: 48 KB L1-Resident SIMD Equality Saturation (E-Graph Superoptimizer)
- Flat SoA e-graph (`M ≤ 2048` e-nodes = ~48 KB, 100% L1D-resident) with 16-wide AVX-512 e-matching (3 bounded rounds, ~40–150 µs/kernel) and exact `x86_zen5.c` (`x86_zen5_lookup`) cost extraction.
- **Exact algebraic synthesis rules (all instructions already in `x86_64_encoder.c`):**
  1. **3-Input Boolean Cone → `vpternlogd/q` (1 uop, 4/cycle):** Evaluates any pure bitwise DAG over ≤ 3 leaves on `(0xF0, 0xCC, 0xAA)` to produce its exact 8-bit truth table directly.
  2. **GF(2)-Affine Byte Cone → `vgf2p8affineqb` (1 uop, 2/cycle):** Inductively verifies GF(2)-linearity of `{xor, shl_const, lshr_const, and_const, or_disjoint}` cones, probes the 8 basis vectors (`0x01..0x80` + `0x00`) in one 8-byte SIMD evaluation, and collapses 8–30 bit-twiddling ops (bit-reverse, nibble-swap, parity, ASCII transform, bit-transpose) into **1 instruction (40×–64× over `clang -O3`)**.
  3. **Table/Bitwise CRC → `vpclmulqdq`:** Detects constant 256-entry GF(2)-linear CRC tables (`table[i ^ j] == table[i] ^ table[j]` checked across the 8 basis entries `table[1..128]`), extracts the generator polynomial, and emits 4-way folded 64-byte `vpclmulqdq` reduction (**15×–40× over `clang -O3`** on unmodified `table_crc` C loops).
  4. **In-Register Constant/Invariant LUT → `vpermi2b` / `vpshufb` / `vpshufbitqmb`:** Promotes loop-indexed tables `≤ 16 B` (`vpshufb`), `≤ 128 B` (`vpermi2b`, 1 uop), or `≤ 256 B` (2× `vpermi2b` + masked blend) into ZMM registers (**15×–30×** on UTF-8/base64/hex/lexer/S-box loops).
  5. **Closed-Form & Bit-Loop Collapse:** Collapses polynomial/geometric sums, `while (x) { x &= x-1; c++; }` → `popcnt`, find-first-bit → `tzcnt`/`lzcnt`, and optimal `mulx`/shift constant division/modulo.

#### Engine B: Non-Affine & Algorithmic AVX-512 Vectorizer
Vectorizes the exact six loop families LLVM leaves scalar:
1. **Page-Safe Early-Exit / Search / Scan (`while (p < end && pred(*p))` / `while (*p && pred(*p))`):** Bounded loops emit 4×64B unrolled scans (`256 B/branch` via `korq` + `kortestq`) + `bzhi`-masked `vmovdqu8{k}{z}` tail (never faults on clear lanes). Sentinel-only loops align the first load down to 64 B (`p & ~63`, which never crosses a 4 KB page boundary because `64 | 4096`) and mask off prefix lanes. **15×–60× over `clang -O3`.**
2. **Stream Compaction (`if (cond(x)) out[k++] = f(x);`):** Guards `out` disjoint from `in` OR safe in-place (`out <= in`, since `k <= i`). Emits **register-form `vpcompress{b,w,d,q}`** (2 uops on Zen 5, never the 8-uop memory form!) + vector/masked store + `k += popcnt(k_mask)`. **20×–80× over `clang -O3`.**
3. **Associative Prefix Scans & Affine Recurrences (`y[i] = y[i-1] ⊕ x[i]`, `y[i] = a*y[i-1] + x[i]`):** 4-stage in-register ZMM Hillis-Steele scan (`valignd` + `vpaddd`/`vpmulld`) + lane-15 broadcast carry. **8×–16× over `clang -O3`.**
4. **Privatized & Conflict-Free Histograms (`h[idx[i]] += d`):** Small domains (`≤ 256` bins, e.g. `histogram_u8`) use 4×/8× L1-privatized stack copies (breaking store-forwarding stalls on repeated keys) + AVX-512 merge (**3×–6×**). Large domains (`> 256` bins, 32/64b) use `vpconflictd/q` conflict-free fast paths.
5. **Outer-Loop SPMD Vectorization:** Packs 16 independent variable-trip inner loops (hash probes, varint decode, trie walks) across ZMM lanes under an `m16` active mask while `k_active != 0` (**5×–14×**).
6. **Small-Array Branchless Sorting Networks (`N ≤ 64`):** Recognizes fixed-size comparison-swap/insertion loops and emits branchless `vpmin`/`vpmax` + `vperm` bitonic/Bose-Nelson networks (**10×–35×**).

#### Engine C: Bounded Zen 5 Polyhedral Loop-Nest & Micro-Kernel Engine
Fixed-bound C + AVX-512 affine matrix solver (`depth ≤ 8`, `refs ≤ 32`, overflow-checked `int64_t`, **50–300 µs/nest**, zero ISL/GMP), consuming C1's preserved `INDEX` / `WfArrayInfo` subscripts directly:
- Exact GCD + Banerjee + bounded Fourier-Motzkin dependence tests; independent schedule validator verifies $\Theta \vec{d} \succ \vec{0}$ for every dependence vector $\vec{d}$ before code emission.
- **9700X-exact cache & register blocking:** `6×32` or `8×32` FP32 ZMM accumulator micro-kernels (12–24 of 32 ZMMs as accumulators, saturating 2×512b FMA + 3×512b load/cycle), **36 KB L1D / 768 KB L2 / 24 MB L3** tiles, on-the-fly 64B-aligned panel packing for `M, N, K ≥ 64` (bypassed for small N!), loop interchange/fusion/distribution, and non-temporal `vmovntdq`/`vmovntps` stores for write-only footprints `> 16 MB`.
- **Bit-exact IEEE-754 without `-ffast-math`:** Tiling, packing, and register-blocking the *parallel* outer dimensions (`i, j`) while keeping the `k` reduction order untouched preserves exact IEEE-754 bits while reaching **>75% of Zen 5's 352 GFLOP/s FP32 / 176 GFLOP/s FP64 single-core peak** (**30×–100× over `clang -O3`** on naive C GEMM).

#### Engine D: Closed-World Whole-Program IPA, AoS → SoA & Interpreter Pinning
- **Unit IPA SCC summaries (`readonly`, `argmemonly`, `nocapture`, `writes_global`):** Unlocks loop store motion across helper calls (where `#3309` previously refused 66 of 68 `sqlite3.c` loops) and eliminates redundant runtime alias checks.
- **Closed-World AoS → SoA & Hot-Cold Struct Splitting:** Uses `WfStructInfo` + Phase 1's per-`struct_id` escape/access masks. Internal non-escaping arrays of structs split hot/cold fields (2×–4× cache capacity) or transpose to parallel typed columns for unit-stride AVX-512 loads (**4×–16×**).
- **Polyvariant Constant & Callback Specialization:** Clones hot callees receiving constant config structs, mode flags, or known function pointers (`qsort` comparators, VFS/pager callbacks) to turn indirect calls into direct inlined code.
- **Interpreter Dispatch Super-Optimization (`sqlite3VdbeExec`, `luaV_execute`):** Pins top 5–6 VM state registers into callee-saved GPRs, enforces slot residency for cold/low-read handler locals at dispatch entry, replicates `jmp *%reg` into every handler tail, outlines cold slow-paths to `.text.cold`, and aligns hot dispatch loops to 64B lines (`#3909`).

#### Engine E: Coupled Exact Zen 5 Hot-Loop Solver & Microarchitectural Layout
- On Stratum 2 hot innermost loops (`≤ 128` machine ops, ~10–40 µs/loop), runs bounded branch-and-bound / PBQP with AVX-512 bit-matrix interference minimizing exact measured 9700X loop throughput from `x86_zen5.c`:
  $$\text{Cycles/Iter} = \max\left(\frac{\text{RecMII}_{\text{lat}}}{U},\; \frac{\sum \text{retired\_ops}}{8},\; \max_{p} \frac{\text{PipeLoad}_p}{\text{PipeWidth}_p},\; \frac{\text{TakenBranches}}{2}\right)$$
- Jointly decides register vs. folded memory operands (e.g., `vcvtsi2ss` mem 2/cyc vs reg 1/cyc), 1-cyc vs 2-cyc `lea`, 3-op BMI2 vs 2-op forms, `zmm16..31` clean allocation (`#3826`, eliminating `vzeroupper`), and `[rsp+disp8]` spill folding vs rematerialization.
- **Zen 5 Hazard & Power-Cap Guard:** Explicitly forbids measured 9700X store-forwarding traps (2×8B→16B loads, partial masked store→reload, 64B cache-line-splitting stack stores) and trims redundant 512-bit traffic (`#199`).
- **ExtTSP / C³ Whole-Program `.text` Layout:** Orders `.text.hot` / `.text.warm` / `.text.cold` straight into `eng->elf_out + 64` (and cross-TU via `link.c`/`link-foreign`) so the hot working set fits in Zen 5's 32 KB L1I & 6K op-cache.

---

## 5. Unified 16-Wide Encoder (`c_wavefront_encode.c` + `x86_64_encoder.c`)

- **Expand `WfMop` from 64 → 128 opcodes:** Two 64-byte LUTs looked up via one `vpermi2b` (still **1 uop** on Zen 5!) adding compact `disp8`/`imm8` encodings (so `.text` stays `≤ clang -O2`), `cmovcc`, `inc`/`dec`, scaled SIB `lea`, RMW memory forms, and BMI1/BMI2 (`shlx`/`shrx`/`sarx`/`andn`/`blsr`/`blsi`/`mulx`) straight in `wf_encode_flush`'s branch-free 16-wide path.
- **Add `WF_MOP_EVEX_SPLICE`:** Mirrors `#4961` D1's `WF_MOP_SPLICE` mechanism. Any AVX-512 / VEX / FP / GFNI / compress / conflict / FMA / x87 span from Stratum 1 or Stratum 2 streams through `x86_64_encoder.c`'s existing 16-wide AVX-512 encoder straight into `eng->text`—zero duplicated EVEX encoding logic.

---

## 6. Four Tiny C1 Hooks to Lock In During `#4961` M1

To guarantee Wavefront-Opt plugs straight onto Wavefront v3 with zero refactoring once `#4961` M1 lands:
1. Keep **`WfRec` 8 bytes** with explicit `IF`/`ELSE`/`LOOP`/`FOR_STEP`/`END`/`CASE`/`SWITCH`/`MID` control records and `extent[]` (already specified in `#4961`).
2. Keep **`INDEX` (subscript) and `MEMBER` (`struct_id`, `field_id`)** as distinct `WfRec` ops in C1 before `-O0`'s C3 table folds them—giving Engines C & D exact multidimensional array and struct-field identity for free.
3. Preserve **`WfTile.amp_mask`** per function span so Phase 1 identifies non-address-taken register-SSA locals in O(1).
4. Reserve `WfMopOp` **64..127** and one **`WF_MOP_EVEX_SPLICE`** slot in `c_wavefront_encode.c`.

---

## 7. Budgets & Targets (Ryzen 7 9700X, 1 Hardware Thread, 5.45 GHz)

### 7.1 Single-Thread Compile Throughput (`-c sqlite3.c`, 9.507 MB, 716K tokens)

| Path | Front End | Opt + Codegen + Encode | Kernel (cold) | Wall (1 thread) | Source Throughput | vs. `clang -O2` |
|---|---:|---:|---:|---:|---:|---:|
| `clang -O2` (9700X measured) | — | — | — | **8,480 ms** | **1.1 MB/s** | `1.0×` |
| Legacy `--tier1` (measured) | 115 ms | 435 ms (5,423 M instrs) | 12 ms | **562 ms** | **16.9 MB/s** | `15×` |
| `#4336` Sweeps (plan) | 12.9 ms (tape) | 18–25 ms (120–245 M instrs) | 5 ms | **30–45 ms** | **210–315 MB/s** | `190–280×` |
| **Wavefront-Opt Base (S0+S1, plan)** | **2.5–5.0 ms** (`#4961` M3/M4) | **4.0–7.5 ms** (22–40 M cyc) | **0.8 ms** | **7.5–13.5 ms** | **0.70–1.27 GB/s** | **`630–1,130×`** |
| **Wavefront-Opt + Stratum 2 (default budget, plan)** | 2.5–5.0 ms | 4.0–7.5 ms + **4–10 ms** S2 | 0.8 ms | **11.5–23.5 ms** | **400–830 MB/s** | **`360–740×`** |
| **Hardware Floor (M5 bound, S0+S1)** | 1.3 ms (7.2 M cyc) | **2.2 ms** (~12 M cyc @ ≥50% disp) | 0.4 ms | **~3.9 ms** | **~2.4 GB/s** | **`~2,170×`** |

**Internal cycle budget for Wavefront-Opt Base (22–40 M cycles on `sqlite3.c`, ~450K live rows):**
- Tile Prescan + Hotness Classifier (64-lane AVX-512): **1.5–2.5 M cyc**
- Unit IPA + Context-Sensitive Inline Bits: **1.5–2.5 M cyc**
- Phase 1 C1 → Folded `WfOptFn` (SSA + pointer forms + GVN + forwarding): **8–14 M cyc** (~15–25 cyc/row)
- Stratum 1 Loop Pass (~30% functions with loops): **2–4 M cyc**
- Fused Backward DCE + Branchless Zen 5 Match + Sparse Liveness + Loop Demand: **4–7 M cyc** (~8–13 cyc/row)
- Fused Forward ZMM Alloc + Direct Emit + Deferred Buckets: **4–8 M cyc** (~8–15 cyc/row)
- Branch Sizing + 128-op 16-wide `wf_encode_flush` + ELF64: **1.0–1.5 M cyc**

### 7.2 Generated Code Quality Targets (`-march=znver5`, vs. `clang -O3 -march=znver5`)

| Benchmark Category | Current `--tier1` | `#4336` Target | **Wavefront-Opt Target** | Primary Engine |
|---|---|---|---|---|
| Stream filter/compact (`if (c) out[k++] = x`) | ~1.0× | ~1.0× | **20×–60× faster** | Engine B (`vpcompress` + `popcnt`) |
| Early-exit / UTF-8 / JSON / delimiter scans | ~0.9× | ~1.0× | **15×–50× faster** | Engine B (page-safe 4×64B + `vpermi2b`) |
| Bit-reverse / GF(2) / LUT / Table CRC (`table_crc`) | ~0.9× | ~1.0× | **15×–60× faster** | Engine A (`vgf2p8affineqb`, `vpermi2b`, `vpclmulqdq`) |
| Prefix sum & affine recurrences (`prefix_sum`) | ~0.9× | ~1.0× | **8×–16× faster** | Engine B (ZMM Hillis-Steele / affine scan) |
| Naive GEMM / 2D stencil / transpose (`matmul_f32/f64`) | 0.06–0.11× | ~1.0× | **15×–100× faster** | Engine C (bit-exact Zen 5 tiling + packing + 6×32 ZMM FMA) |
| Small-array sorting (`N ≤ 64`) | ~0.9× | ~1.0× | **10×–35× faster** | Engine B (branchless ZMM bitonic networks) |
| `#2743` 19 Zen 5 array loops (geomean) | 0.30–0.77× | 0.95× | **1.5×–3.0× faster** | Engines A+B+E (`kmov+popcnt`, 4× ZMM interleaving) |
| Closed-world AoS kernels | ~0.7× | ~1.0× | **3×–12× faster** | Engine D (AoS→SoA + hot/cold splitting) |
| `speedtest1` & `Lua 5.4.8` (5 scripts) | 0.90–0.93× | 1.00–1.02× | **1.15×–1.5× faster** | Engine D (IPA/specialization/dispatch pin) + Engine E + ExtTSP |
| Self-hosted compiler (`-c sqlite3.c`) | 0.35–0.40× | 0.95× | **1.25×–1.8× faster** | Native 128b pairs, inline `memcpy`, `vpternlog`/`vpermi2b`, zero forwarding stalls |

---

## 8. Staged Delivery Ladder, 9700X Gates & Refutation Criteria

Every gate runs on the locked Ryzen 7 9700X (`exclusive.sh`, `taskset -c 2`, multiple code placements / link orders, interleaved Williams A/B, non-multiplexed hardware counters, sustained + `--after-scalar 200` per `docs/coding-style.md`, raw evidence to `buster-performance`).

| Milestone | Depends On | Scope | 9700X Gate | Refuted If |
|---|---|---|---|---|
| **W0** | `#4961` M0 (done) & M1 (`C1` `WfRec[]`) | `WfOptFn` builder directly on C1 `WfRec[]` + `WfTile.amp_mask` + `WfStructInfo` + strict `IrFunction` `--verify` exporter + frozen **Beyond-LLVM Quality Portfolio** (checked vs `clang -O0`) | C1 → folded `WfOptFn` + 32B summaries **≤ 7 M cycles** on `sqlite3.c`; 100% IR interpreter parity on corpora | Bypassing `Tier0Function` saves `< 25%` front-half cycles vs `#4337` Sweep 1 |
| **W1** | Parallel with `#4961` M2/M3 | **Stratum 0** (`.text.wf_hot_opt ≤ 20 KB`, 128-op `wf_encode_flush` with `disp8`/`imm8`/`cmov`/BMI2, branchless table matcher + deferred buckets, ZMM Belady, 4-wide `Opt-T4`, Phase 1/2 unit streaming + tiny-unit bypass) | On 70% acyclic `sqlite3.c` funcs: **≤ 30 cyc/row**, **≤ 0.08 mispredicts/row**, **≥ 50% dispatch retirement**, `.text` & cycles **≤ `clang -O2`** | Fails to beat `#4336` scalar sweeps by `≥ 2.5×` cyc/row, or `> 15%` of rows spill to buckets / LUTs overflow L1 |
| **W2** | `#4961` M3 (front ≤ 13.5 M cyc) | **Stratum 1** (structured-loop rotate/LICM/LSR, demand-driven headers, dispatch slot residency for `sqlite3VdbeExec`/`luaV_execute`, 4×-interleaved AVX-512 vectorize via `WF_MOP_EVEX_SPLICE`, `<immintrin.h>` vector lowering via `WfStructInfo.is_vector`, cold-stub tail sinking, 64B align) | Whole `-c sqlite3.c` (1 thread, warm) **≤ 14 ms** (≥ 680 MB/s); `speedtest1 ≤ 0.95×`, Lua `≤ 0.93×` `clang -O2`; 19 array loops `≤ 0.85×` `clang -O3` | Whole compile exceeds `25 ms`, or `sqlite3VdbeExec` / `luaV_execute` lags `clang -O2` |
| **W3** | After W2 | **Stratum 2 Engines A & B** (48 KB Zone-2 L1 SIMD e-graph: `vpternlog`/`vgf2p8affineqb`/`vpclmulqdq`/`vpermi2b` LUTs + `x86_zen5.c` extraction; page-safe 4×64B early-exit scan, `vpcompress` compaction, ZMM prefix scan, privatized/`vpconflict` histograms, bitonic sort networks) | **≥ 10×** faster than `clang -O3 -march=znver5` across filter/compact, early-exit scan, prefix scan, GF(2)/LUT/CRC, small sort; `≤ +5 ms` on `sqlite3.c`; 0 guard-page or Csmith/YARPGen failures | E-graph exceeds `1 ms/kernel` or fails to fire on natural unmodified C loops |
| **W4** | After W2 | **Stratum 2 Engine C** (bounded affine matrix solver directly on C1 `INDEX` + `WfArrayInfo`, bit-exact Zen 5 L1/L2/L3 tiling, packing, `6×32`/`8×32` ZMM FMA micro-kernels, fusion/distribution, NT stores) | Naive C `matmul_f32`/`f64` **≥ 75% Zen 5 single-core peak** (**30×–100×** vs `clang -O3`, **bit-exact IEEE-754**); 2D stencil & transpose **≥ 5×–20×**; `≤ 0.5 ms/nest` | Small-N matrices (`< 32²`) regress `> 5%` from guard/packing overhead |
| **W5** | After W3–W4 | **Stratum 2 Engines D & E** (unit IPA summaries, closed-world AoS→SoA & hot-cold splitting on `WfStructInfo`, polyvariant specialization, coupled exact `x86_zen5.c` hot-loop solver + store-forwarding/power-cap guard, ExtTSP `.text.hot/.warm/.cold` layout) | Closed-world AoS **≥ 4×** `clang -O3`; `speedtest1 ≤ 0.85×`, Lua `≤ 0.80×`, self-host `≤ 0.80×` `clang -O3`; whole `-c sqlite3.c` (1 thread) **≤ 18 ms** (≥ 525 MB/s) | Coupled exact loop solver gains `< 5%` over Stratum 1 (remedy: gate Engine E strictly to loops with detected port imbalance or spills) |

---

## 9. Correctness, Verification & Constraints

- **Strict C semantics preserved throughout:** `-fwrapv`, `-fno-strict-aliasing`, strict IEEE-754 / `FENV_ACCESS` (no silent FP reassociation; `-ffast-math` strictly opt-in), `volatile`, atomics, guard-page safety, and strict separation of host AVX-512 vs. generated `-march` target (`x86_target_forms`).
- **Zero Release verification cost; complete oracles under `--verify` & CI:** On-demand `WfOptFn` → strict `IrFunction` exporter (`ir_verify`, `ir_interpreter`), `tier1_certificate_check`, `x86_validate`, basis-vector linearity proofs for GFNI/CRC/ternlog synthesis, independent polyhedral dependence-matrix checker ($\Theta \vec{d} \succ \vec{0}$), `--bisect-fn` per-function fallback, planted-fault mutation tests, c-testsuite (220/220), SQLite CLI/Tcl/speedtest1, Lua, musl, RAD Debugger, 3-stage self-host bootstrap, ASan/UBSan/MSan, and ≥ 1,000-program Csmith + YARPGen differential campaigns.
- **Pure C + AVX-512, zero external dependencies:** Original project code (`Apache-2.0 WITH LLVM-exception`), single vector-first implementation (`#2924`), no ISL/Z3/GMP/third-party IR libraries.

---
Agent session: ses_d9596223affeN394Vup4j53w52 (OpenCode session ID; no share URL is exposed)
Model: google-ai-plan / gemini-4-neon (Gemini 4 Neon)
