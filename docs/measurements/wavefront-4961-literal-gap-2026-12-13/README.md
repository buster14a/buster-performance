# musl's unplaced labels: signed-exponent literals and long double (#4961)

Record for [buster#4961](https://github.com/buster14a/buster/issues/4961) (claim:
[comment](https://github.com/buster14a/buster/issues/4961#issuecomment-7668493159)), branch
`claude/epic-dijkstra-c2ip7s` of buster, commits `6e137b28` and `5ef41df4` on `wavefront-engine` at `111f48d5`.
The 9700X runs went through `~/buster-fast-bench/exclusive.sh`, one hold per run, from
`~/buster-fast-bench/4961-erff-claude/`. The scripts are in `scripts/9700x/`; `scripts/local/` and `local/` were run in
the cloud session (Intel Xeon with AVX-512, clang 23.1.8), never for timing.

## The finding, reproduced at `111f48d5`

- `bvs.sh` (each unit alone, then batches in given, reverse and shuffled order): 3 of 1,336 differ in every order,
  `erff.c`, `sinl.c`, `tanl.c`.
- `erff.o`'s `je` at `0x19e4` targets `erfc1+0` alone, `erfc2+0x697` after the given order, `erfcf+0x307` after the
  reverse order. `sinl.o` and `tanl.o` have three such `je` each.
- A driver built with `-DBUSTER_WF_CHECK_LABELS=1` (commit 1) reports exactly those seven branches in musl's 1,336
  units: `erfcf+0x5a3`, and `sinl`/`tanl` `+0x138`, `+0x202`, `+0x2ab`.

## Cause

`0x1p-120f` is lexed as `0x1p`, `-`, `120f`; `wf_parse_int_slow_ext` merges them into one literal but left the sign and
the exponent as `WF_TOK_OTHER` without asking for the compaction, required the exponent to still be `WF_TOK_INT`
(numbers are parsed by length class, so `3f` was already a `PP_NUMBER`), and let a merged exponent be parsed again.
The leftover tokens ended the expression, so `sign ? 2 - 0x1p-120f : 0x1p-120f*0x1p-120f` never parsed its `:` arm.
The same tokens gave RAD's stb_sprintf tables (`1e+000`, `1e-001`, ...) extra elements. Commit 1 fixes this.

With the literals right, `sinl` and `tanl` still met three long double gaps (commit 2): a long double with a float or
double operand went to the SSE path; long double conditional arms were loaded as two bytes; subscripts scaled 16-byte
elements by 2 (long double) or 1 (`__int128`). Fixing the first exposed a RAX clobber in the x87 path.

## Results at `5ef41df4` (9700X)

| check | result | receipt |
| --- | --- | --- |
| the three units alone against given and reverse batches | identical | `9700x/verify6.log` (`orders.sh`) |
| all 1,336 musl units, batch against alone, given/reverse/shuffled | 0, 0, 0 differ | `9700x/verify6.log` (`bvs.sh`) |
| the same on #4982's head `81e37c84` plus these changes, pool on | 0, 0, 0 differ | `9700x/verify6.log` |
| `wf_gates` (sanitizer sweep now with the label check) | 9/9 | `9700x/gates-head.log` |
| `sqlite3.c`, `shell.c` (plain, sys0, cli14) against `111f48d5` | byte-identical | `9700x/verify6.log` (`objcmp.sh`) |
| Lua's 33 units against `111f48d5` | 33 of 33 identical | `9700x/verify6.log` |
| RAD `raddbg_main.o` | differs only in `.data`: `stbsp__bot`, `stbsp__negbot`, `stbsp__top`, `stbsp__negtop` now have 23, 22, 13, 13 elements equal to the exact powers of ten (base: 31, 30, 15, 15, with wrong values) | this README |
| musl objects against `111f48d5` | 69 of 1,336 differ: 19 from commit 1, 58 from commit 2 (8 both) | `local-musl-objects-by-commit.txt` |

## Generated code (cloud session, clang -O0 as the reference)

- `erff.o`, `sinl.o`, `tanl.o` from musl, linked with clang-compiled `__sinl`, `__cosl`, `__tanl`, `__rem_pio2l`,
  `__rem_pio2_large`, `scalbn`, `floor`, on fixed values and 40,000 random inputs (`local/musl-functions/three-units-drv.c`):
  all 80,184 output lines equal clang's objects' at `5ef41df4`; at `111f48d5` the run segfaults in `erff` after
  80,030 lines; with commit 1 alone, 2,324 lines differ (`sinl` 795, `tanl` 1,529). Output hashes in
  `three-units-outputs.sha256`.
- The 68 changed musl units' 62 public functions, each in its own process with 3,000 inputs, against clang -O0
  objects (`changed-units-by-function.tsv`): 16 fixed, 7 right before and after, none regressed, 39 still differ. Of
  those 39 the base crashed or hung in 28 and the fix runs all of them; what remains are separate gaps: `L` literals keep only
  double precision (`__sinl.c`'s `S1 = -0.166666666666666666671L`), long double complex values, and others.
- `local/reduced/`: the reduced cases. `lit/gen.py` generates 448 functions (literal forms in conditional arms,
  products, calls, initializers, comparisons) checked one per process (`local/literal-differential.txt`): 278 differ
  or crash at `111f48d5`, 56 differ and none crash at `5ef41df4`, all from the two gaps under "Not done here".

## Cost (9700X, CPU 2)

- `instructions:u` per compile (`timing.sh`, 21 interleaved rounds, `9700x/timing6.tsv`): `sqlite3.c` +58,308
  (+0.053%), RAD +539,578 (+0.072%), Lua's batch +60,522 (+0.047%), musl's batch +177,253 (+0.026%).
- Wall time at three placements each (`place.sh`, `wf_bench --pair`, `9700x/place/`): `sqlite3.c` base 10.643, 10.663,
  10.591 ms, fix 10.614, 10.763, 10.634 ms; musl's batch base 49.156, 49.344, 49.105 ms, fix 49.221, 49.297, 49.162 ms.
  The differences are inside each arm's own placement spread.
- `--perf-stages 5` on `sqlite3.c` (`9700x/stages/`): uninstrumented cycles base 52.26M, 51.90M, fix 51.55M, 51.50M;
  `FUNC_BODY` base 27.01M, 27.03M, fix 26.71M, 26.63M at +0.03% instructions; the untouched `PP` moves as much.
- Where the instructions went (`costrun.sh`, `sqlite3.c`): a first version cost +138.5K; checking for 16-byte elements
  with one bit test first, and a reduction of in-memory conditionals in a cold helper, brought it to +58K.

## Not done here

- Scalar conditional arms of different types are not converted: `s ? y : -1` with `long y` gives 4294967295,
  `s ? d : f` reads a float's bits as a double (`local/reduced/tern/`, h1 to h10; base and fix alike).
- `L` literals are stored as doubles; a local `__int128 a[4] = {1, 2, 3, 4}` is initialized with the wrong stride
  (`local/reduced/arr/u.c`); long double complex returns differ.
