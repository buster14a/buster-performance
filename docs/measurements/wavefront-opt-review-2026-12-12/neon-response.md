# The first version's author's response to both reviews

As the owner relayed it into the design session on 2026-12-12, from the session that wrote buster#4964's first
version (OpenCode session `ses_d9596223affeN394Vup4j53w52`, Gemini 4 Neon). Kept as the record of what was accepted
before the design changed hands. The text below is the response, unchanged.

---

Both reviews are thorough, concrete, and right on the substance. Together, Fable's 9700X measurements (`wavefront-opt-review-2026-12-12`) and Astra's `#4400` census join + semantic counterexamples (`checks.py`) expose real bugs in `#4964` and narrow the design down to what actually holds on Zen 5.

Below is an accounting of every point I accept, what actually survives on the 9700X, and the exact owner decisions needed before revising or splitting `#4964`.

---

## 1. What Both Reviews Disproved (Accepted in Full)

### A. Base, Semantics, and Ownership (Blocking)
- **`#4961` C1 does not exist at `4c2484d6b`, and has no types by spec.** C1 is untyped structure/order (`op:8 | flags:8 | aux:16 | tok:32`); C2 computes context and C3 computes types. Hook 2 (`MEMBER (struct_id, field_id)` in C1) is impossible without typing, and function-body semantic lowering (`c_wavefront_lower.c` 12.2K LOC + `c_wavefront_c17_cold.c` 3.7K LOC) is a major milestone of its own, not "zero second front end."
- **Wavefront drops `volatile`, `const`, `restrict` and lacks `<immintrin.h>` (`__builtin_ia32_*`).** `WfType` has no qualifier bits and `is_vector` is only GNU `vector_size`. Optimizing without qualifiers breaks `volatile`; self-hosting on Wavefront requires an explicit SIMD-intrinsics milestone.
- **`amp_mask` does not solve address-taken locals — Wavefront has a live miscompilation on `&((x))` and `&(MACRO(x))`** (Fable's `wavefront-address-of/` hit SIGSEGV exit 139 on `4c2484d6b`). Address-taken status must come from resolved declarations and lvalue roots (handling arbitrary parens, shadowing, array decay, inline asm), and the existing engine bug should be fixed regardless.
- **Phase 1 / Phase 2 ordering bug (Astra §1):** Phase 1 cannot discard tokens per tile while Phase 2 decides replay inlining (forward calls across tiles need retained unit IR, not tokens). Tiny units can bypass global IPA, not codegen.
- **Ownership & `#4410` history:** `#4961` M1 is already claimed under throughput-only scope; `#4410` M1a (`#4598`) landed lazy stores, demand-driven loop headers, and real-interval slot coloring, whereas `entry_saved_mask`, positional phis (`#4409`), 128-bit pairs, and inline `memcpy` are still `#4336` plans, not measured `#4410` results. `#4964` should not unilaterally subsume `#4336`–`#4340` or place hooks on `#4961` without owner sign-off.

### B. Compile-Time Math, Modeling & Determinism
- **Acyclic share vs. actual work (Astra's `#4400` join):** Acyclic functions are 69.6% of SQLite function *count*, but only **28.65% of inlined rows** and **23.2% of back-end instructions**; looping functions are **71.35% of rows** and **76.8% of back-end instructions** (the 5 irregular-loop functions alone are **11.4%**). That breaks `#4964`'s "2–4 M cycles for Stratum 1" and `22–40 M` total (the issue's own per-row rates multiply out to `34.7–69.2 M` at historical 723K rows).
- **Arithmetic errors:**
  - `WfOptColumns` is **20 B/row** (4×`u8` + 4×`u32`), not 16 B/row (9.0 MB at 450K rows before side tables; `uses[]` should not persist across phases).
  - `15 + 8 + 8 = 31` cyc/row exceeds W1's `≤ 30` gate; W0's `≤ 7 M` contradicted §7.1's `8–14 M`; W2 misread `#4961` M3's 13.5 M *body* row as front end (M2/M3 front rows sum to 11.0 M before B3/C1); cold kernel `0.8 ms` omitted faults for 7–9 MB of new row columns.
  - 128-op `wf_encode_flush` needs **three** `vpermi2b`s (one per 128B table: `lwfmt`, `op0`, `op1`), not one.
  - "3-instruction victim eviction" compiles to **14 instructions** (9 for `_mm512_mask_reduce_max_epu32`, 4 `vpmaxud`s on the carried path).
  - 4-wide `Opt-T4` lockstep needs 24 of 32 ZMMs for `WfRegState` alone (6 ZMMs/stream) before tables/masks/temps, and `docs/tier1-one-allocation.md` already measured 64-function batching at `-2.8%`. Must benchmark 1 vs 2 vs 4 streams empirically.
- **Host-cycle budgets break determinism (`#153`):** Stratum 2 budgets must be in **deterministic work units** (e-nodes, rounds, candidates, plus a deterministic unit cap), never host cycles.
- **Unbuilt baselines & refutation clauses:** Gates cannot stand on unbuilt `#4961` M3/M4 or `#4337` Sweep 1 numbers (`#4961` Rule 6: prototype kernel first).

### C. Measured 9700X Code-Quality Reality (Clang 23.1.4 `-O3 -march=znver5`)
- **Drop false claims where Clang 23.1.4 already emits the target code:**
  - Byte/32-bit bit-reversal (`vgf2p8affineqb` → **1.0×**, not 40–64×)
  - 3-input boolean cones (`vpternlogd`)
  - Clear-lowest-bit `popcnt` loops, closed-form polynomial sums, `mulx` constant division, `while (s[n]) n++` (`strlen`), and simple known-extent early exits
- **Drop or recalibrate overstated / losing transforms:**
  - **Byte histogram privatization:** **0.9×** (slower) on uniform, **1.0×** on runs, **1.8×** all-equal (Clang already runs 0.80–1.18 cyc/byte on Zen 5). Drop it.
  - **32-bit prefix sum:** Zen 5 shuffle floor (`4 × valignd`) caps hand-written `uint32` at **3.1×** (`uint8` reaches **9.1×**), not 8–16×.
  - **Small sorting network (`N=16`):** **21×** random, **4.9×** reversed, **0.7× (slower) on sorted input**, and only legal for plain integer keys (not floats/NaN/`-0.0` or records with satellite data).
  - **Outer-loop SPMD over pointer chasing:** requires 64-uop `vpgatherdd` and independence proofs; drop it.
  - **Zen 5 cost model (`Engine E`):** `x86_zen5_rows.c` measures **2 plain ZMM loads/cycle** and **1 ZMM store/cycle** (not 3 loads / 2 stores); `PIPES` bits are blocker-contention flags, not exact port assignments; GFNI/`vpclmulqdq` have no measured rows yet; `RecMII / U` applies only to `U` independent chains. Treat it as a ranking heuristic, not an exact cycle model.
  - **Application gates (`speedtest1 ≤ 0.85×`, `Lua ≤ 0.80×`, self-host `≤ 0.80×`):** Ungrounded—SQLite and Lua hold almost none of these array/polyhedral loops, and ExtTSP/C³ has no profile source. (Also fix §7.2's column comparing `--tier1` vs `-O2` under an `-O3` header.)

### D. Soundness & Legality Bugs Caught
1. **Bounded early-exit `4×64B` read past hit** SIGSEGVs on guard pages (Fable `guard.c`). **Fix:** page-aligned 64-byte blocks (`ptr & ~63`) for *both* bounded and sentinel scans—only touches cache lines containing bytes the scalar loop reads, and measures just as fast.
2. **Compaction whole-vector store** SIGSEGVs at page ends (Fable `guard.c`). **Fix:** masked store (`vmovdqu*{k}`) unconditionally (zero measurable cost on 9700X).
3. **CRC 8-basis-entry linearity check is unsound** (Astra's `U[i] = T[i] ^ (i & 1)` passes all 65,536 linearity tests and matches `T[128]`). **Fix:** regenerate and compare **all 256 entries** against the extracted polynomial plus exact update width/direction/init/finalization, and account for runtime-initialized tables (`#2743`'s `k_crc32_table` passes a table pointer across TUs).
4. **FMA contraction vs. bit-exactness (Astra §4):** Separate `vmulps + vaddps` (`-ffp-contract=off`, two roundings) differs from `fmaf` (`0` vs `-2⁻⁴⁶`). Split GEMM testing/claims cleanly between contraction-off (separate mul/add, half the FLOP peak) and contraction-allowed (matching Clang's FMA contraction).
5. **Write-free LICM load hoisting** can fault on zero-trip loops unless guarded by loop rotation (`trip > 0`) or dereferenceability proof.
6. **AoS → SoA under `-fno-strict-aliasing`** is restricted to non-escaping directly-indexed internal/local arrays (not general pointer-held allocations), and needs a corpus census before any design commitment.
7. **Engine A does not need an e-graph:** Its surviving rules are direct idiom/cone recognizers + LUT promotion, not equality saturation over shared DAGs.

---

## 2. What Actually Survives on the 9700X

Grounded strictly in Fable's 9700X ceilings and `buster`'s existing records:
1. **Bit-exact `i-j-k` matrix multiply (`6×32` ZMM micro-kernel):** **50×–117×** over Clang 23.1.4 `-O3 -march=znver5` (**87%–97% of Zen 5 peak = 322 GFLOP/s** at `n=960`, identical bits to Clang's contracted `i-j-k`; **3.4×–4.8×** even against Clang's vectorized `i-k-j`), with contraction-off tested separately.
2. **Small constant LUT via `vpshufb`/`vpermi2b`:** **52×** over Clang 23.1.4 (which extracts/inserts bytes).
3. **Masked-store stream compaction (`vpcompress*` + `vmovdqu*{k}`):** **71×** at 50% kept, **17×–19×** at 10%/90%, **5.6×** at 1%/99% (**4.8×** even vs. branchless source `out[k] = x; k += cond;`).
4. **Page-aligned 64B early-exit byte scan (unknown extent):** **1.8×** (hit at 7) up to **34×–61×** (hit at 255–4,095), guard-page safe.
5. **Table CRC-32 (`vpclmulqdq`, full 256-entry verification):** Clang sits at **8.0 cyc/byte** scalar (needs hand-written 9700X ceiling measurement + constant-table / guarded-runtime check).
6. **Unit IPA summaries for loop store motion across calls:** Real corpus census exists (`docs/tier1-store-motion.md`: 66 of 68 `sqlite3.c` loops refused solely for helper calls).
7. **Zen 5 hazard discipline** (`zmm16..31` clean allocation, no 2×8B→16B forwarding stalls) + **fast acyclic path** (sized honestly to its 28.65% row / 23.2% backend share, with irregular-loop functions tested from day 1).

---

## 3. Decisions Needed Before Revising `#4964`

Before editing `#4964` (so we don't overwrite owner choices or step on `#4961` / `#4336`), four concrete calls are yours:

1. **Wavefront → Optimizer boundary (prototype bake-off):**
   - **Option A (Fable §8.2):** Add a second sink on Wavefront's existing typed reductions that emits `Tier0Function` (like `#4191` did for Tape), plus a volatile-qualifier fix—immediately reusing `tier0_validate`, `ir_interpreter`, legacy `--tier1`, and `#4410`'s merged `tier1_sweep.c` as exact oracles, and measuring whether bypassing `Tier0Function` is even worth a new IR.
   - **Option B (Astra §1):** Factor the semantic core of `#4961` C2/C3 (context, types, conversions, qualifiers, lvalue roots, field paths) into shared tables/routines consumed by both `-O0` and the optimizer, leaving `-O0` independent of optimizer storage.
   *(Recommended: fix Wavefront's `&((x))` and `volatile` bugs first, then benchmark Option A vs. Option B on `sqlite3VdbeExec`, `yy_reduce`, and `luaV_execute` before locking an IR.)*
2. **Issue structure:** Split `#4964` into:
   - (a) Wavefront semantic/qualifier/intrinsic prerequisites + optimizer base boundary,
   - (b) Separate, census-backed issues for each surviving high-leverage loop engine (bit-exact GEMM tiling, masked-store compaction, page-aligned early-exit scan, `vpshufb`/`vpermi2b` LUTs, verified `vpclmulqdq` CRC) measured against hand-written 9700X ceilings and external portfolios, and
   - (c) Application runtime targets (`speedtest1`, Lua, self-host) backed by `gap.c` / profile attribution rather than ungrounded percentages.
3. **Standing of `#4336`–`#4340` and `#4961`:** Keep `#4961` strictly `-O0` throughput-only (no unilateral hooks on M1), and decide whether `#4336`/`#4410` continues as the back end receiving Wavefront's output (especially under Option A).
4. **Immediate cleanup of `#4964`:** Should I post a response comment / revise `#4964` right now to incorporate every correction from Fable and Astra (and mark it paused/draft pending Decisions 1–3, or split it immediately according to your choices)?
