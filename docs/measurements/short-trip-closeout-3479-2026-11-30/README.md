# #3479's close-out: what the short-call harness resolves, and speedtest1's vectorizer cost

[buster#3479](https://github.com/buster14a/buster/issues/3479) after [PR 3815](https://github.com/buster14a/buster/pull/3815), on main `ecfef4b6`. Two questions were left:

- The last round of short-call measurements had single-residue outliers.
- The issue's "possibly related" item: #3421's vectorizer default cost speedtest1 4.6 M instructions at znver5.

## Single-residue outliers are the harness's own (`harness/`)

The data is the [`short-trip-matmul-registers-3479-2026-11-30`](../short-trip-matmul-registers-3479-2026-11-30) record's round (`results/r1.tar.xz`) and objects (`objects/sha256.txt`). In it, about 50 kernel and trip-count cells read 5–19% slower than the scalar control at one entry residue of four.

`harness/identical.py` takes the kernels whose function is byte for byte the same in all four variants (`scalar`, `main`, `cand`, `cscalar`, addresses aside). The harness puts each kernel's entry at the same residue modulo 64 in every variant. So identical code at one residue differs only in where else it lies: its address past 64 bytes, and its neighbours. Any spread between those variants is the harness's own (`harness/identical.txt`):

- **znver5:** 6 kernels are identical in all four variants. `find_u8` reads 1.04–1.09 for `cand` at residue 16 from n = 3 to 17, against 1.00 for the others. Of 288 cells, 6 read ≥ 1.05 and 2 read ≤ 0.95.
- **x86-64:** 19 kernels are identical. At residue 32, `max_i32` reads 1.03–1.06 for `main`, 1.06–1.16 for `cand` and 1.12–1.34 for `cscalar`. Of 912 cells, 16 read ≥ 1.05 and 22 read ≤ 0.95.

`harness/averaged.py` takes each variant's geometric mean over the four residues (`harness/averaged.txt`):

- **x86-64:** the cells at 1.03 or more are all `max_i32`'s. Its code is identical in all four variants, and `cscalar` itself averages 1.04–1.09 there.
- **znver5:** three cells, each within 0.011 of `main`'s own vector code:
  - `i32_to_f32` n = 15 (1.031) and `scale_u8` n = 15 (1.043) are each one residue's spike.
  - `stencil3_u8` n = 8 (1.046) reads 1.00 at residue 48 and 1.05–1.10 at the others, as `main` does. Its short path is the scalar control's loop byte for byte, plus one compare and branch on `n` (#3479's design) and a `vzeroupper`, whose replacement by a NOP changed nothing within 0.1% in #3762's record ([`short-trip-scalar-path-3479-2026-11-29`](../short-trip-scalar-path-3479-2026-11-29), `candZ`). At residue 48 the branch costs nothing too.

Single-residue differences of this size have no code cause the harness can show.

## speedtest1's vectorizer cost at znver5 (`speedtest1/`)

`speedtest1/build.sh` builds speedtest1 (`--size 5`, testset mix1) with main `ecfef4b6` at znver5 (#1189's flags): `vec` with the loop vectorizer (the default) and `novec` without it. Each is linked at 8 placements. Both give the verification hash. The vectorizer takes 4 of 2,190 loops (`report-vec.txt`).

`speedtest1/run.sh`: five rounds on the 9700X, each one locked run of every placement and both sides, `perf stat` on CPU 2 (`speedtest1/summary.txt`):

| | `novec` | `vec` |
| --- | ---: | ---: |
| instructions | 2,323.75 M | 2,328.38 M (+4.62 M, +0.199%) |
| cycles (median over placements) | 719.41 M | 716.36 M |

100 ln(`vec` / `novec`) cycles: mean −0.23, range −1.27..+1.10, `vec` slower at 2 of 8 placements. The instructions are #3421's +4.6 M, unchanged by #3479's work; they cost no cycles.

### Where the 4.62 M are (`upper/`)

A function whose code names a ymm or zmm register below 16 gets a `vzeroupper` before each call and each return (#2830). That placement is per function, not per block. `sqlite3VdbeExec`'s vectorized loop makes it such a function: its 650 call sites and its return each get one, and there are 707 across the six functions with vectorized loops.

`tools/bpcount.c` is a ptrace counter: an `int3` at each of those 707 addresses, one speedtest1 run, the hits per address. It ran in a cloud container whose host has AVX-512, on the non-PIE `vec` image at placement 0 (`upper/vzeroupper-addresses.txt`, `upper/vzeroupper-hits.txt`, `upper/vzeroupper-by-function.txt`):

| Function | `vzeroupper` executions | sites executed |
| --- | ---: | ---: |
| `sqlite3VdbeExec` | 4,573,732 | 170 |
| `unixShmLock` | 47,775 | 5 |
| `sqlite3SrcListEnlarge` | 3,872 | 3 |
| `sqlite3_randomness` | 3,140 | 10 |
| `sqlite3ParseUri` | 101 | 6 |
| total | 4,628,620 | 194 |

The total is the whole difference in instructions: 4,628,620 against 4.62 M. None of it comes from a short call's guards.

### Why `sqlite3VdbeExec` is dirty, and an experiment

`sqlite3VdbeExec`'s code names zmm0 to zmm15 in three ways:

1. **Call saves.** Around a call, Tier 1 saves a vector register at the function's widest vector width (`prepared.vector_bytes`). Once the vectorized loop gives the function 64-byte vectors, a scalar `double` live across a call is saved and reloaded as `vmovdqu32 zmm0`. The reload makes the upper state dirty again after every such call.
2. **Constant splats.** The loop's splats take zmm0 and zmm1. `tier1_emit_cfg_vector_constraints` keeps them below 16 from their pattern's upper-register roles.
3. **The vector scratch register.** Its multiplication reduction's `vextracti64x4 ymm15` uses xmm15. The same register appears as `zmm15` in masked merges (`sum_i32`) and two-table permutes (`sqlite3FkLocateIndex`).

`upper/avoided-wide-experiment.patch` (on `ecfef4b6`) tries the allocator's side alone. A new `Tier1CfgInput.avoided_wide` makes every range of a 32- or 64-byte vector value avoid ymm0 to ymm15 where the function's vector values may take zmm16 to zmm31. That is the allocator's soft preference (#2767), as `avoided_general` is (#2819). With it:

- **The harness's kernels at znver5:** 8 of 19 functions that held a `vzeroupper` hold none: `add_i32`, `clamp_i32`, `copy_u8`, `count_eq_u8`, `fill_u32`, `i32_to_f32`, `matmul_f32` and `saxpy_f32`.
- **speedtest1:** `sqlite3_randomness`, `unixShmLock` and `sqlite3SrcListEnlarge` hold none. `sqlite3VdbeExec` keeps its 651 to causes 1–3, `sqlite3FkLocateIndex` to cause 3 and `sqlite3ParseUri` to cause 2.

Removing the 4.6 M needs causes 1–3 as well, or per-block placement: a clear where a vectorized loop's blocks exit to clean code, and none before calls only clean blocks reach. Either one changes #2830's upper-state handling, the code certificate's `vzeroupper` rules and `test-tier1-masks`' placement checks. That is outside #3479, whose short calls it doesn't affect. The experiment is not in buster.
