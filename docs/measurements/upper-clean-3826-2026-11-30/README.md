# Wide vectors above xmm15, so a vectorized loop leaves its function clean (#3826)

[buster#3826](https://github.com/buster14a/buster/issues/3826): at znver5, Tier 1's loop vectorizer cost speedtest1 4.62 M instructions, every one a `vzeroupper` before a call, 98.8% of them in `sqlite3VdbeExec` (the record [`short-trip-closeout-3479-2026-11-30`](../short-trip-closeout-3479-2026-11-30)). The candidate is buster's branch `claude/serene-hopper-e3d6f3`, measured on main `cde94d26` (`base` below; the branch was then rebased on `a2136077`, touching none of its files).

## The change

#2830 puts a `vzeroupper` before every call and return of a function whose code names ymm0 to ymm15 or zmm0 to zmm15. At a target with AVX512VL, where a function's vectors may take xmm16 to xmm31, the candidate keeps such a function's code above xmm15:

1. **Call saves at the value's own width** (`tier1_emit_cfg_vector_save_form`), at least 16 bytes, not the function's widest: the issue's cause 1, a `double` saved and reloaded as zmm0.
2. **Splats.** A splat of a constant puts its lane in the scratch general register by a request whose record stays empty until `x86_choose_forms` fills it. `tier1_select_upper_vector_roles` read that record as a form the target refuses and kept every splat below xmm16: the issue's cause 2. It now skips the request's record.
3. **A wide scratch.** The highest free upper register, zmm31, is the function's wide scratch, which no value then takes (`Tier1EmitPrepared.wide_scratch`). A kernel whose records name the vector scratch xmm15 in EVEX forms alone names zmm31 instead (`tier1_select_wide_scratch`, in `tier1_emit_cfg_kernel`, which the code certificate's regeneration shares), and so do an edge's moves of a wide vector: the issue's cause 3.
4. **Reductions.** A zmm reduction's first combination stays in the scratch, and the next halving takes its upper half into the destination, a 16-byte value then written as an xmm register alone. Main wrote it as `ymm0`.
5. **The allocator's preference** (the issue's `avoided-wide-experiment.patch`): every range of a 32- or 64-byte vector avoids ymm0 to ymm15 (`Tier1CfgInput.avoided_wide`), only where the function can then be clean: no wide vector must stay below xmm16, the ABI passes none in a vector register, and they never outnumber the upper registers left to them (`tier1_cfg_wide_peak`).
6. **The scan.** Such a function's vectors are allocated by the scan, not the coloring (`Tier1AllocationInput.scan_classes`), as they were while every splat stayed below xmm16 (a constrained interval keeps the coloring from its class).
7. **The prediction.** `zero_upper` was predicted from the values' types and checked on the code, a wrong guess costing a second emission. The CFG consumer now predicts it from its allocation before its records (`tier1_emit_cfg_upper_allocated`): dirty where a 32- or 64-byte vector has a fragment below xmm16, where the function has no wide scratch, or where a parameter's, an argument's or a result's ymm or zmm part is in a vector register (`Tier1EmitPrepared.upper_named`).

## speedtest1 at znver5 (`speedtest1/`)

`speedtest1/build.sh` builds speedtest1 (`--size 5`, testset mix1, #1189's flags) by base and the candidate, each with the loop vectorizer (`vec`) and without it (`novec`, `--tier1-passes=-vectorize`), the candidate's objects with `--verify` too, each linked after a pad object at 8 placements. All four give the verification hash (checked in the cloud container). `speedtest1/run.sh`: five rounds on the 9700X, each one locked run of every placement and build, the order rotating, `perf stat` on CPU 2; all 160 runs exited 0 (`summary.txt`, `results.tar.xz`):

| build | instructions (median) | cycles (median over placements) |
| --- | ---: | ---: |
| base `novec` | 2,323,850,436 | 718.41 M |
| base `vec` | 2,328,475,556 (+4,625,120, +0.199%) | 718.87 M |
| cand `novec` | 2,323,850,433 | 717.39 M |
| cand `vec` | 2,323,846,929 (−3,504) | 719.92 M |

The vectorizer's cost is gone: the candidate's `vec` runs 3,504 instructions fewer than its `novec` (the acceptance asks for 0.05%). 100 ln(`vec` / `novec`) cycles: base −0.05 (range −0.91..+0.73), candidate +0.38 (−1.08..+1.78); candidate / base `vec` +0.30 (−1.05..+1.86), against −0.13 (−0.87..+0.58) for `novec`, whose code is the same bytes on both sides: within the setup's spread. An earlier candidate's run (`results-first-candidate.tar.xz`, `summary-first-candidate.txt`; its code 6 records longer, the same `vzeroupper`s gone) read the same 3,504 instructions fewer with the vectorizer than without, and +0.18 (−0.87..+1.70) cycles against base's `vec`. Both runs' counts of the same images differ by about 92 K instructions from one hold to the other.

`speedtest1/vzeroupper.txt`: base's `vec` code has 707 `vzeroupper`s in six functions, the candidate's none; `novec` has none, and its assembly is the same bytes on both sides. The candidate's `vec` code has 713 records fewer than base's (`--tier1-report`: 356,316 against 357,029) and base's spills, reloads, call saves and edge moves exactly; `--verify` certifies 1,223 functions.

## main.c (`allocation/`, `prediction/`, `compile/`)

`allocation/main-c-variants.txt` compiles main.c (`--tier1 -c -march=znver5`) by base and seven versions of the candidate. The first one, with the preference everywhere and the coloring, left 479 `vzeroupper`s where base has 2,351, but made 6,997 vector copies where base makes 5,152:

- With every splat now free to take an upper register, functions whose only constrained values were splats left the scan for the coloring. The coloring gives a start the register of the interval that ended last at its level: in a two-table permute (`vpermt2d`, whose destination is its first table) often the dying second table's, which the kernel then saves through the scratch and replaces with a copy of the first. `x86_encode_16` named the scratch 560 times instead of 128, with 392 more copies; without the splat change (`nosplat`) the copies went back to 5,131. The scan for such functions (`final`) keeps `x86_encode_16` base's code, register 15 renamed to 31.
- In functions that stay dirty anyway (more wide vectors live at once than upper registers, or one that must stay low), the preference only bent the allocation into copies: without the two tests, 649 more copies and 530 more edge moves (`nogates`).
- Allowing wide vectors the upper registers alone (`hard`) spilled 1,516 more values and reloaded 3,043 more.

The final candidate: 479 `vzeroupper`s, 5,094 vector copies, 2,094 records and 7,680 bytes of text fewer than base; 15 more spill stores and 38 more reloads, 34 more edge moves.

`tools/upper-trace.patch` prints each function's prediction and whether its code is dirty. Over main.c's compile (`prediction/`), 249 functions have a 32- or 64-byte value: 52 clean, all predicted clean, and 197 dirty, all predicted dirty. A first version predicted 32 of the dirty ones clean, each storing a by-value aggregate parameter's zmm part into its copy at the entry (`main-c-first.txt`); `tier1_select_parameters_wide` now counts those. One more function is dirty with no wide value, by such a parameter, and is mispredicted as base mispredicts it.

`compile/run.sh`: main.c's and sqlite3.c's `--tier1 --lanes 1 -c -march=znver5` compiles by base and the candidate, both built on the 9700X (`BUSTER_HOST_ARCH=znver5`, Release), five rounds of one locked run, each six compiles of each build in alternating order, `perf stat` on CPU 2 (`summary.txt`, `results.tar.xz`):

| compile | instructions | cycles (median) |
| --- | ---: | ---: |
| main.c | 18,642.08 M → 18,650.04 M (+0.043%) | 7,264.82 M → 7,257.38 M (−0.10%) |
| sqlite3.c | 6,701.36 M → 6,706.08 M (+0.070%) | 2,933.35 M → 2,926.70 M (−0.23%) |

The candidate's cycles range overlaps base's in both (`summary.txt`): no slower, and the cycle medians' differences are within the half percent that layout alone moves these compiles. The coloring candidate's run (`summary-coloring-candidate.txt`) read main.c −0.063% and sqlite3.c +0.042% instructions, so the final candidate's compile of main.c runs about 20 M instructions more than that one's. sqlite3.c's +4.7 M are not attributed: only six of its functions have a wide vector.

## The kernels (`kernels/`, `harness/`)

`kernels/objects.sh` builds #3479's 25 kernels (`--tier1 --tier1-strict -O2 -ffp-contract=off -march=TARGET -ffreestanding`) by base (`main`, and `scalar`: `--tier1-passes=-vectorize`) and the candidate (`cand`, also `--verify`). At znver5 each of base's 19 vectorized kernels has a `vzeroupper` before its return (`kernels/vzeroupper.txt`), the candidate's none; the candidate's object has 1,397 records (base 1,432) and 12 vector copies (base 23). At x86-64 base's and the candidate's objects are the same bytes.

`harness/build.sh` builds #3479's two harnesses from those objects; the images' digests are `harness/full-images.sha256` and `harness/short-images.sha256` (`results.tar.xz` has the runs).

**The 8 KB harness** (#3762's, `harness/run-full.sh`): the kernels' object 0, 16, 32 and 48 bytes past a 64-byte boundary, main, the candidate and clang -O2 at both targets, three rounds of one locked run of all 24 images; every output agreed with clang's (`harness/full-summary.txt`):

| 19 loops / clang | 0 | 16 | 32 | 48 | median over placements |
| --- | ---: | ---: | ---: | ---: | ---: |
| znver5 `main` | 1.2297 | 1.2739 | 1.2705 | 1.2712 | 1.2427 |
| znver5 `cand` | 1.2722 | 1.2724 | 1.2337 | 1.2580 | 1.2421 |
| x86-64 `main` | 1.9951 | 1.9585 | 2.0264 | 2.0103 | 2.0003 |
| x86-64 `cand` | 1.9945 | 1.9732 | 2.0304 | 2.0090 | 2.0088 |

At znver5 the candidate reads 0.9995 of main over placements (0.971 to 1.035 at each). At x86-64, whose objects are the same bytes on both sides, 1.0043 (0.999 to 1.008), and its `add_i32` 1.043 (0.993 to 1.098): the harness's own spread. An earlier candidate's three rounds (its kernels with 17 more copies) read 1.0027 at znver5 and 0.9992 at x86-64.

**The short-call harness** (#3479's matched entries, `harness/run-short.sh`): `scalar`, `main` and `cand` at znver5, each kernel's entry at the same residue modulo 64 in every variant, two runs of six rounds at each of four residues, one locked run per image on CPU 2; every digest agreed (`harness/short-summary.txt`, `harness/short-versus.txt`). The 19 loops' geometric mean over `scalar` is the candidate's within main's range over residues at every trip count from 0 to 65 (n = 1: 0.993..1.000 against 0.996..1.001; n = 16: 0.470..0.495 against 0.473..0.494). No kernel is 3% slower than main at every residue up to n = 17, and one is 3% faster at every residue: `stencil3_u8` at n = 8, 0.954..0.959. #3479's close-out read main 1.046 over scalar in that cell, and a `nop` in its `vzeroupper`'s place changed nothing there within 0.1%, so the gain is not the `vzeroupper`'s alone.

## Tests

In the cloud container the candidate passes `test-tier1-select` (1,523,125 checks), `test-tier1-emit` (393,251), `test-tier1-masks` (211,122; 26 of its functions' code is dirty, base's 44), `test-tier1-pipeline --cross-check`, `test-tier1-wide`, `test-tier1-allocation`, `test-tier1-frame`, `test-tier1-frame-execution`, `test-tier1-schedule`, `test-tier1-liveness`, `test-ir-vectorize`, `test-tier1-cfg-source` (the SIMD fixtures, and sqlite3.c at znver5), `test-tier0 --cross-check` and `test-checker-driver`'s 16 parts (266,559 checks; CI's clang 23.1.4 first on PATH), all with no failures. `check-call-graph`, the unity ownership check and CI's `vector` host build (its Tier 1 suites rerun) pass.
