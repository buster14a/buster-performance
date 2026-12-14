# Review of buster#4964, "Wavefront-Opt"

Of [the issue](https://github.com/buster14a/buster/issues/4964) as it stood on 2026-12-12 at 13:32 UTC
(`issue-4964-as-reviewed.md`). The owner asked for the review. He had given the design session this prompt, with the
note that the wavefront engine will replace the tape path: "design a new optimizer path to reach full single-thread
Zen 5 machine throughput and to achieve code quality orders of magnitude better than clang/LLVM's generated code".
The measurements are in [the README](README.md); "measured" below means on the 9700X, against Clang 23.1.4 at
`-O3 -march=znver5`.

## Verdict

The issue is not ready to track work. Four reasons, in order of weight:

1. **The base is not there.** The record stream it forks from does not exist, has no types where it is specified, and
   the engine under it drops facts an optimizer needs (section 1).
2. **No compile-time row has a measurement behind it**, and several do not add up (section 2).
3. **About half of the "10× to 100× over clang" claims fail a check.** Clang already emits the proposed instruction for
   five of the loop shapes; two measure far under their range; five hold, some only on favourable inputs (section 3).
   Two of the forms as described fault on legal programs (section 4).
4. **Nothing ties an engine to a loop in the corpora.** The repository's own counts say SQLite and Lua hold almost none
   of these loops, yet the gates put both 15% and 20% under `clang -O3`'s cycles (section 5).

On the prompt's second half: code "orders of magnitude better than clang's" exists for a few loop shapes. The matrix
product is the clear case: 117 times clang's code with the same bits. It does not exist as a property of a compiler.
On the programs this repository measures, its best optimizing path is about 1.09 times clang -O2's cycles on
speedtest1, and the issue estimates no mechanism that would reverse that. (The compiler built by itself last read 2.5
to 2.9 times clang's cycles on 2026-11-12, before unit inlining; no current figure exists. See "Corrections".)

## 1. The base

1. **C1 does not exist, and as specified it has no types.** #4961 gives the record as `op:8 | flags:8 | aux:16 | tok:32`,
   calls C1 "M1's bake-off", has M1 change no engine file, and computes "types, operand forms" in C3. At `4c2484d6b`
   the engine has no `WfRec[]`, `extent[]` or `WF_MOP_SPLICE` (`WfRec…` names the recorder's types), and M0's recording
   holds 61,719 events for 549,647 body tokens with no leaf or control record. Two consequences:
   - Hook 2 cannot be met: a `MEMBER (struct_id, field_id)` record needs its left operand's type, which C1 does not have.
   - "Sharing 100% of Wavefront's front end … zero second front end" is false for function bodies. Typing,
     conversions, lvalues, bit-fields, calls, variadics, initializers, compound literals, statement expressions,
     `switch`, computed goto, atomics, builtins, inline assembly, `__int128`, `long double` and vector types live in
     `c_wavefront_lower.c` (12,233 lines) and `c_wavefront_c17_cold.c` (3,713), as handlers that emit x86. An optimizer
     needs all of it again, producing rows. W0 gives that one milestone and 7 M cycles.
2. **The engine drops qualifiers.** `volatile`, `const` and `restrict` are skipped as tokens
   (`c_wavefront_lower.c:1171`, `:1465`, `:1622` and a dozen more) and `WfType`'s 24 bits have none
   (`c_wavefront_base.h:274-285`). Nothing at -O0 needs them. §9 lists `volatile` as preserved; with load forwarding it
   would not be.
3. **The engine has about 25 SIMD intrinsics, not the set the headers use.** `wf_eval_extra_builtin_cold`
   (`c_wavefront_c17_cold.c:2278-2736`) takes about 25 `__builtin_ia32_*` names, and `is_vector` is the GNU
   `vector_size` attribute (`:1330`), a pseudo-struct in a stack slot. #4961 records that RAD's predefines keep
   `<immintrin.h>` out. Premise 5 and W2 build on "`<immintrin.h>` plumbing", and W5's self-host gate needs the
   compiler's own sources to compile. Neither issue plans that work. (Corrected: see "Corrections".)
4. **Address-taken locals are not "already solved"** (premise 3). `amp_mask` marks `&` tokens; the local comes from the
   next one or two tokens (`wf_scan_addr_taken_cold`, `c_wavefront_lower.c:9038`). `&((x))`, and `&(M(x))` where
   `M(v)` is `(v)`, are missed: today's engine stores through `x`'s value and the program faults (README, section 4).
   That is a wrong-code bug in the engine now. A builder that takes the same set as its register locals inherits it.
5. **"~41% fewer input records than `Tier0Function`"** is #4337's share of `CONST` and `LOCAL` entries (22.5% + 18.8%
   of 371,515). #4961's C1 has one record per node, leaves included. No count of C1's records exists.
6. **Other owners' work.** §6 asks four things of #4961's M1, which another session claimed, against gates amended
   today. The issue also calls #4336 to #4340 subsumed, where #4410's M1a merged on 2026-12-09 (buster#4598) and M1b is
   next. And #4961 was decided as throughput only, with today's code quality kept. The hooks, the sweeps' standing and
   that scope each need the owner, and comments on those issues.
7. **"Empirical breakthroughs proven in #4410/#4471"** lists seven. Three were built and measured: lazy stores (#4460),
   demand-driven loop headers and real-interval slot coloring (M1a). `entry_saved_mask`, positional phis, 128-bit pairs
   and inline `memcpy` are plans of #4336's steps 1b, 2 and 4.

## 2. Compile time

1. **Every plan row stands on another plan.** "Front end 2.5–5.0 ms" is #4961's whole compile after M4 and M3 (12.9 and
   27.2 M cycles). Today's measurement is 55.4 M, and #4961 says of its own body row that no measured kernel is behind
   it. The optimizer's 22–40 M has no prototype. For scale:
   - Measured: today's engine spends 27.06 M cycles on the same bodies with no optimization, and 1.78 M encoding.
   - Measured: the one sweep allocator built (#4471) spends 880 instructions a row on `emit` alone.
   - Planned, not built: #4336's budget for these passes is 120 to 245 M instructions, 323 to 660 a typed entry.
   - W1 gates 30 cycles a row with half the slots retiring: 120 retired operations a row for everything from SSA
     construction to emission. The legacy pipeline retires 26% of its slots and the wavefront engine 24.7%.
2. **The repository measured batching functions.** Stages over batches of 64 functions gave −2.8%, and −3.5% at 16,384
   entries a batch: "the starvation is in the stages' own short, branchy loops, not in cycling through the stages"
   (`docs/tier1-one-allocation.md`, "What the counters say"). #4336 §8 kept its sweeps ordered for that reason.
   Stratum 0 asserts the opposite and cites neither. Lockstep over functions is #4961's C1-T, which M1 has yet to
   measure and whose census gives four streams 68% to 75% occupancy.
3. **Arithmetic.**
   - The row is 20 bytes, not 16: four `uint8_t` and four `uint32_t` columns. 350 to 450 K rows are 7.0 to 9.0 MB.
   - Three rates miss their rows. At the issue's 450 K rows, "15–25 cyc/row" is 6.8 to 11.3 M (the row: 8–14 M),
     "8–13" is 3.6 to 5.9 M (4–7 M) and "8–15" is 3.6 to 6.8 M (4–8 M). The rows fit 500 to 560 K rows.
   - Stratum 0's target (18–35 cycles a row) and W1's gate (≤ 30) are under the sum of their parts' low ends:
     15 + 8 + 8 = 31.
   - W0's gate (≤ 7 M for C1 to folded rows) is under §7.1's own line for it (8–14 M).
   - "Stratum 1: 60–120 cycles/row" and "Stratum 1 Loop Pass: 2–4 M" hold together only if loop functions hold 17 to
     67 K rows, 4% to 15% of 450 K. 30.4% of sqlite3.c's functions have loops, the large ones among them.
   - The cold kernel cell (0.8 ms) is #4961's M3 figure for a compile that now also touches 7 to 9 MB of row columns.
   - W2's "#4961 M3 (front ≤ 13.5 M cyc)" is M3's body row. The front end's rows sum to 11.0 M after M2.
4. **A budget in host cycles** (200 K to 2 M a kernel) makes the object depend on the machine and its load. Byte-identical
   objects (#4336's gate D) and `--bisect-fn` need budgets in work units: e-nodes, rounds, candidates.
5. **"Victim eviction in 3 instructions"** compiles to 14, nine of them the reduction (`premises/victim.c`), on the
   allocator's carried path. The per-row rates were not derived from code.

## 3. Generated code, claim by claim

| loop | the issue | clang 23.1.4 | hand-written AVX-512 over clang's code |
| --- | --- | --- | --- |
| bit reversal of bytes | 40×–64× | already `vgf2p8affineqb` on zmm | 1.0× |
| three-input boolean cone | clang "misses `vpternlogd`" | `vpternlogd` | |
| bit-count loop, polynomial sum, constant division | Engine A rule 5 | `popcnt`, a closed form, `mulx` | |
| `while (s[n]) n++` | 15×–60× | a call to `strlen` | |
| early exit, extent known | "refuses" | vectorized | |
| early exit, extent unknown | 15×–60× | scalar | 1.8× with the hit at byte 7, 8.6× at 63, 14.7× at 127, 34× at 255, 50× to 61× from 1,023 |
| compaction | 20×–80× | scalar | 71× at 50% kept, 17× to 19× at 10% and 90%, 5.6× at 1% and 99% |
| prefix sum | 8×–16× | scalar | `uint32` 3.1× (three forms tried); `uint8` 9.1× |
| byte histogram | 3×–6× | scalar | 0.9× uniform, 1.0× runs, 1.8× all equal |
| 16-entry table | 15×–30× | extracts and inserts | 52× |
| table CRC | 15×–40× | scalar, 8.0 cycles a byte | not built |
| matrix product, i-j-k | 30×–100×, ≥ 75% of peak, bit-exact | one scalar FMA chain | 50× to 117×, 87% to 97% of peak, same bits |
| sort of 16 | 10×–35× | scalar | 21× random, 4.9× reversed, 0.7× sorted |

- **Wrong premise** (rows 1 to 5): Engine A's rules 1, 2 and 5 and part of Engine B's family 1 are things clang does.
- **Far under the range:** 32-bit prefix sums and histograms. Clang's histogram loop already runs at 0.80 to 1.18
  cycles a byte on this core, repeated keys included, so the store-forwarding premise does not hold here.
- **Real only on some inputs:** compaction needs an unpredictable selector, scans a hit past 128 bytes, the network an
  unsorted input. Written `out[k] = x; k += c;` in the source, compaction is 4.8× from the ceiling. Against the same
  product written i-k-j, the matrix kernel is 3.4× to 4.8×.
- **Holds:** the bit-exact matrix product, the 16-entry table, and probably the CRC.

## 4. Legality

1. **Bounded early exits as described fault.** "4×64B unrolled scans" read up to the bound, and a bound is not a promise
   that the bytes exist. `find(p, 4096, c)` on the last 16 bytes of a page, hit at byte 3: the plain loop returns 3,
   that form dies of SIGSEGV. Aligned blocks are safe for bounded and sentinel loops alike and measure as fast.
2. **Compaction's "vector/masked store"** must be the masked one. The whole-vector store writes up to 15 elements the
   plain loop never writes, and faults when `out` ends a page. The masked store costs nothing measurable.
3. **A sorting network equals an insertion sort only for integer keys.** Floats have NaN and −0.0, and records have
   satellite data. On sorted input, which is what insertion sort is chosen for, it runs at 0.7 to 0.8 times the speed.
4. **Outer-loop SPMD** over "hash probes, varint decode, trie walks" needs a load per lane: a gather, which §3.2 itself
   prices at 64 operations on Zen 5. It also needs proof that iterations are independent. No kernel, no estimate.
5. **AoS to SoA under `-fno-strict-aliasing`** is legal only for arrays no pointer can reach from outside the proof:
   internal or local arrays indexed directly. Anything allocated and held through a pointer is out. No corpus count.
6. **The CRC rule** must check the table's linearity on all 256 entries and that the table is the extracted
   polynomial's. "Checked across the 8 basis entries" is neither.

## 5. Coverage and gates

1. **Where the loops are.** Tier 1's vectorizer takes 4 of 2,190 loops in speedtest1's build (#3826); "one in Lua, and
   one or three in `sqlite3.c`", with both programs inside placement noise (`docs/tier1-loop-vectorization.md`). The
   issue's Regime 5 says the same. So W2's and W5's program gates (speedtest1 ≤ 0.95× then 0.85×, Lua ≤ 0.93× then
   0.80×, self-host ≤ 0.80× clang) rest on IPA, dispatch work and layout, with no estimate for any. The one such
   effect measured, a dispatch loop that straddles a line, is 0.5% of speedtest1 (#3909).
2. **"The hot 2–5%" has no source.** There is no profile; ExtTSP and C³ order code by measured frequencies. The default
   Stratum 2 budget pays for 10 to 250 kernels where sqlite3.c has 2,190 loops, and the prescan that picks them is not
   specified.
3. **The portfolio is written by the session that builds the engines** (W0). W3's gate, ≥ 10× on filter, scan, prefix
   scan, GF(2)/LUT/CRC and small sort, cannot be met on two of the five as measured (32-bit prefix 3.1×, bit reversal
   1.0×) and depends on the input for the other three.
4. **Refutation clauses lean on things that do not exist**: "#4336 scalar sweeps" cycles a row (W1), "#4337 Sweep 1"
   (W0). W5's clause carries its own remedy. W2 gates at 14 ms and is refuted at 25.

## 6. Smaller errors

- §7.2's "Current `--tier1`" column is against clang -O2 (#4336's ratios inverted) under a header that says -O3.
- `c_wavefront_base.h:269–282` is `:274-285`; `:928–929` is `:928` and `:930`.
- Engine A's five rules are cone evaluations and idiom matches. None needs an e-graph, and "exact" extraction over a
  graph with shared nodes needs a method.

## 7. What holds

- **Bit-exact tiling of the matrix product.** Twelve chains in the plain loop's order reach 97% of the peak.
- **Small tables by `vpshufb`**, compaction of unpredictable data, long scans, random small sorts.
- **An acyclic fast path**: 69.6% of sqlite3.c's functions and 77.8% of Lua's have no loop (#4336).
- **Unit summaries for store motion across calls**, the one lever with a census: of the 68 loops in speedtest1's unit
  that store to a promotable object, 66 call a function (`docs/tier1-store-motion.md`, "The corpora").
- **The hazard rules** (no 2×8 to 16 byte forwarding, zmm16 to zmm31) are this repository's measured ones.
- **Regime 5's sentence**, that pointer-chasing programs cannot gain 10×.

## 8. Before a milestone is claimed

1. **Split the issue**: the optimizer's base on wavefront; the loop engines, each its own issue; the program targets.
2. **Decide the IR boundary by measurement.** One candidate needs no new IR: give the engine's reductions a second sink
   that writes the typed stream, as #4191 set out for tape. `tier0_validate`, the IR interpreter, legacy `--tier1` and the
   merged sweeps then run on wavefront's output and are its oracle, and W0's "saves < 25%" can be tested. Either way
   the typed lowering of bodies is its own milestone, with the qualifier and intrinsic gaps on its list.
3. **A census per engine before its design**: candidate loops and their share of run time in sqlite3.c under
   speedtest1, Lua, musl, RAD and the compiler's own sources. An engine with no instance waits.
4. **Replace the ranges with measured ceilings**, each with its inputs and its losing cases, and drop what clang does.
5. **A kernel behind each compile-time row** before it is a gate (#4961's rule 6), with the arithmetic fixed and the
   row arena charged.
6. **Budgets in work units**, so objects stay byte-identical.
7. **Aligned blocks, masked stores, integer keys**, and each transform's runtime checks written out.
8. **A portfolio from outside the session**: existing suites, under `LICENSING.md`.
9. **The owner's decisions**: what continues on #4336 to #4340, #4961's scope, the four hooks.
10. **Fix the address-of scan** in the engine, whatever happens here.

## Corrections (2026-12-12, after publication)

- **Section 1, point 3** said "no `__builtin_ia32_*` anywhere". A search for the full prefix missed them: the engine
  matches the names after `__builtin_` (`"ia32_pshufb128"` and so on), about 25 of them. The point stands as
  rewritten above: 25 names are not the headers' set, and no issue plans the rest.
- **The verdict** gave "2.5 to 2.9 times on the compiler itself" as today's standing. That is
  `docs/tier1-unit-inlining.md`'s figure of 2026-11-12, for a scalar x86-64 host build, before unit inlining. Nothing
  newer is recorded, so the sentence now says so.
- **The array loops.** #4336's "3.37×" (quoted by the issue, not by this review) is from a compiler without today's
  vectorizer rules; the record of 2026-11-23 has 1.32× for the 19 loops.

## Other reviews and the author's response

- `astra/review.md` and `astra/checks.py`: a review by GPT 6.3 Astra, relayed by the owner as files (no session
  identifier given), with the script that reproduces its checks. It adds the join of the #4400 census by function
  (acyclic functions are 28.65% of inlined rows and 23.2% of back-end work), the phase-order fault, the CRC
  counterexample and the contraction case.
- `neon-response.md`: the first version's author's response to both reviews, as the owner relayed it.

The owner then handed the design to this session
([claim](https://github.com/buster14a/buster/issues/4964#issuecomment-7654801204)).

---
Agent session: https://claude.ai/code/session_01TiDLnuzeJ4BKzRe1HPXDyD
