# T1.1 census: strict floating sums in nests (buster#4967)

Loop transform T1 ([buster#4967](https://github.com/buster14a/buster/issues/4967), part of #5520 M3 / Track 2)
vectorizes a strict floating sum across the outer index of a nest, one lane per outer iteration, each lane keeping
the plain loop's order. T1.1 is its recognizer in report-only mode. This record has its counts over the corpora,
with clang 23's loop-vectorizer remark as the cross-check.

- Recognizer: `src/buster/compiler/c_wavefront_opt_t1.c`, run through `tools/wavefront/wf_opt_b1_test.c --t1-list`,
  buster at `417def2c4` (branch `claude/keen-heisenberg-ohikyp`, PR linked from the issue).
- Machine: a 4-CPU cloud container (AVX-512), not the 9700X. Nothing here is timed except the recognizer's own scan,
  which no shipped binary runs.
- Cross-check: Ubuntu clang 23.1.8, `-O3 -march=znver5 -Rpass-analysis=loop-vectorize`, counting
  `cannot prove it is safe to reorder floating-point operations`.

## Shapes

Each sum found in an innermost loop gets the first of #4967's conditions that B1's IR shows it fails:

| shape | meaning |
| --- | --- |
| `fast` | a link may be reassociated: clang's ordinary reduction, not T1's |
| `single` | no enclosing loop: the issue's "none" row (1×) |
| `effect` | the inner loop calls, has inline asm, a volatile or atomic access, or stores something besides the sum |
| `bound` | the inner trip count may move with the outer index (condition 2) |
| `stride` | an operand or the result is not affine with unit stride across the outer index (matrix times vector) |
| `unit` | a T1 candidate: every condition the IR can show holds; overlap (condition 1) stays a run-time check |

A sum is a floating header phi whose latch value is a chain of `fadd`/`fsub` (accumulator first)/`fma` (accumulator
last) links back to it, each used once in the loop (register sum), or a store of such a chain from a load of the
same loop-invariant address (memory sum, as in `c[i][j] += a[i][k] * b[k][j]`). A running value read inside its loop
(a prefix sum) is not a sum.

## Counts

| corpus | B1 coverage | functions with an fadd | sums | fast | single | effect | bound | stride | **unit** | clang remarks |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `sqlite3.c` (3.53) | 2,544/2,544 fns | 3 | 0 | 0 | 0 | 0 | 0 | 0 | **0** | 0 |
| Lua 5.4.8, 33 units | 1,092/1,092 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | **0** | 0 |
| musl 1.2.5, 1,268 units | 1,267 units, 2,733/2,817 fns | 97 | 7 | 0 | 4 | 0 | 1 | 0 | **2** | 10 |
| RAD `raddbg_main.c` | 3,359/3,416 fns | 55 | 11 | 0 | 9 | 2 | 0 | 0 | **0** | 1 |
| compiler's main unit (`src/buster/compiler/main.c`) | 1,226/1,439 fns | 0 | 0 | 0 | 0 | 0 | 0 | 0 | **0** | 0 |
| M0 suite (`track2_plain.c`, `track2_legality.c`) | 44/44 | 9 | 8 | 0 | 0 | 0 | 0 | 1 | **7** | 8 |
| PolyBench/C 4.2.1, 30 kernels × {double, float} | 62 builds | | 66 | 0 | 0 | 8 | 16 | 8 | **34** | 54 |

### Coverage: what each row scanned

A count is over the IR B1 built, and a `0` on a partial scan says nothing about the rest. Per corpus (`raw/*.t1.txt`
holds B1's `[b1_sink_refuse]` line for every refused function):

| corpus | units attempted / built | functions built / total | refused by B1 | built but rejected by B1's verifier (scanned with `--no-verify`) | scan |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | 1 / 1 | 2,544 / 2,544 | 0 | 0 | full |
| Lua 5.4.8 | 33 / 33 | 1,092 / 1,092 | 0 | 0 | full |
| musl 1.2.5 | 1,268 / 1,267 (`locale/iconv.c` fails B1's front end) | 2,733 / 2,817 (iconv.c's functions not in the total) | 84 | 0 | partial |
| RAD `raddbg_main.c` | 1 / 1 | 3,359 / 3,416 | 57 | 1 (`str8_cstring_capped`) | partial |
| compiler's main unit `main.c` | 1 / 1 | 1,226 / 1,439 | 213 | 1 (`lane_test_cost_lane`) | partial |
| `wf_driver.c` (wavefront compiler unit) | 1 / 0 (file-scope `asm`) | 0 | all | 0 | **none** |
| M0 suite | 2 / 2 | 44 / 44 | 0 | 0 | full |
| PolyBench/C 4.2.1 | 62 / 62 | 252 / 252 | 0 | 0 | full |

What the unscanned part can hold:

- **musl:** the 84 refused functions are 79 `__syscall4`/`__syscall5`/`__syscall6` inline-asm wrappers (41, 14 and 24) (one copy per
  unit that includes them), `__res_msend_rc`, `strspn`, `strcspn`, `twoway_memmem` and `twoway_strstr`. None has
  floating code. `iconv.c` converts characters, and clang has no remark in it.
- **RAD:** 57 refused (builtins, address of a non-lvalue, vector conversions: CPUID, SHA-NI, DWARF and COFF
  parsing, `rb_thread_entry_point`, `e_interpret`, ...). The rejected function `str8_cstring_capped` has no loop.
  clang's only remark in the unit (`draw/draw.c:678`) is in `dr_truncated_fancy_run_fuzzy_matches`, which was scanned.
  clang's remark is not a full oracle (its legality checks stop some loops first), so RAD's `0` covers 98.3% of its
  functions, not all of them.
- **`main.c`:** 213 refused (vector ops, builtins). The rejected function `lane_test_cost_lane` has no loop. clang has no
  remark anywhere in the unit, refused functions included, nor in `wf_driver.c`, which B1 refuses whole.
- **Clang remarks against scanned functions:** in musl and RAD, every remark falls in a scanned function.

`raw/*.t1.txt` lists every sum (`t1-sum`, unit, function, shape, `reg`/`mem`, type); `raw/clang.*.txt` lists every
remark's location.

**Outside the suite, in the four product corpora and the compiler, T1 has two instances,** both in musl's
`src/math/__rem_pio2_large.c`: `q[i] = Σ_j x[j] * f[jx+i-j]` at lines 293 and 356, f64, whose inner trip count `jx + 1`
is at most 5. The recognizer puts line 396 (`k <= jz - i`) in `bound` and the file's four other sums in `single`.

**The numeric set has 17 candidate loops per data type in 11 of PolyBench's 30 kernels:** 2mm 2, 3mm 3, correlation 3,
covariance 2, doitgen 1, gemver 1, gramschmidt 1, lu 1, ludcmp 1, mvt 1, trmm 1. gemm, syrk and syr2k are written
i-k-j (no sum; clang vectorizes them). Per #4967 only counts are recorded: the source stays upstream.

## Cross-check against clang

- **sqlite3.c 0/0, Lua 0/0, main unit 0/0** (`tools/wavefront/wf_driver.c`, the wavefront compiler's unit, also has no
  remark; B1 refuses it for its file-scope `asm`). The issue's "1 in the compiler's main unit" was the main unit that
  #5156 deleted.
- **M0 suite 8/8**: clang's remarks are the two matmuls, FIR, matrix-vector and `naive_matmul_ijk` in
  `track2_plain.c` and the three non-`restrict` overlap fixtures in `track2_legality.c`; the recognizer gives the
  seven as `unit` and matrix-vector as `stride`, the issue's 3.2–3.4× row.
- **musl 7 of 10**: clang's seven remarks in `__rem_pio2_large.c` are the recognizer's seven sums. The other three
  (`math/jn.c:120`, `math/jnf.c:69`, `stdio/vfprintf.c:225`) are products (`a *= i`, `round *= 16`), outside T1.
- **RAD 1 vs 11**: clang's one remark (`draw/draw.c:678`, `advance += piece->advance`) is a running value read
  inside its loop, which is not a sum here; the recognizer's eleven sums sit in loops clang's legality checks stop
  before the reduction check (calls, memory dependences).
- **PolyBench 54 vs 66**, per kernel (ours/clang, both types): 2mm 4/4, 3mm 6/6, atax 2/2, bicg 2/0, cholesky 4/2,
  correlation 6/6, covariance 4/4, doitgen 2/4, durbin 2/2, gemver 4/4, gesummv 4/0, gramschmidt 4/4, lu 4/0,
  ludcmp 8/8, mvt 4/4, symm 2/2, trisolv 2/2, trmm 2/0. clang stops earlier on bicg, gesummv, lu, trmm and one of cholesky's two
  (memory dependences: other stores in the loop, or a sum into an array it also reads), and reports doitgen's loop
  twice at the same location.

## Recognizer cost

Not linked into `buster-wf-opt` or `buster-wf-cc`. One pass over the opcode column skips functions without an `fadd`,
`fsub` or `fma`; on `sqlite3.c` (3 such functions of 2,544) the scan takes 1.3 ms on fresh scratch pages, 0.75 ms
warm, 0.2 ms of it that pass, in the container. In a transform that pass belongs in B1's emission, and the loop
forest is M3's loop engine's; T1.4 gates compile time.

## Caveats

- B1 builds with this container's headers. RAD and the compiler's unit need two shadow copies of clang 23.1.8's
  `avx512fp16intrin.h` / `avx512vlfp16intrin.h` with `_Float16 _Complex` replaced (the optimizing path refuses
  `_Complex`; no loop reads those functions), and run with `--no-verify`: B1's verifier rejects one function in each,
  neither with a loop (raddbg `str8_cstring_capped`, call signature; `main.c` `lane_test_cost_lane`, leaf flag). See
  "Coverage" for everything B1 did not build.
  musl's `src/locale/iconv.c` fails B1's front end. These are B1's, not the recognizer's.
- The compiler's unit is built with the host ISA macros defined by hand (`-D__AVX512F__=1` ...), as B1's default
  configuration has no `-march`; 213 of its 1,439 functions are refused (vector ops, builtins).
- The derivative analysis lets integer extensions and truncations through: the report does not prove the absence
  of wrapping. T1.2's transform must.

## Rerun

```sh
bash tools/ci/fetch-wavefront.sh "$IN"        # from buster
git clone https://github.com/MatthiasJReisinger/PolyBenchC-4.2.1 "$POLY"   # at 3e872547cef7e5c9909422ef1e6af03cf4e56072
clang -std=c17 -O3 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront \
    tools/wavefront/wf_opt_b1_test.c -o "$OUT/b1" -lm
bash census.sh "$OUT/b1" "$IN" "$REPO" "$POLY" "$OUT"
bash clang_remarks.sh "$IN" "$REPO" "$POLY" "$OUT"
```

RAD needs `pkg-config libfreetype-dev libx11-dev libxext-dev libxfixes-dev libxrandr-dev libgl-dev libegl-dev`;
`fetch-wavefront.sh` needs `zstd`.
