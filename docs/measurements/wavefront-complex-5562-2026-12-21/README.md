# Wavefront complex types (#5562), 2026-12-21

buster [#5562](https://github.com/buster14a/buster/issues/5562): the wavefront `-O0` engine compiles `float`,
`double` and `long double _Complex` (head `f046fbd521a1` on main `b5086bc`), replacing #5684's refusal.

## 9700X A/B (`9700x/`)

`bench3.sh` ran on benchpress under `exclusive.sh`, one hold per run. Binaries were built in a cloud container
with clang 23.1.8, `-O3 -march=znver5` as `docs/commands/wavefront.md` builds `buster-wf-cc`:

| arm | commit | sha256 |
| --- | --- | --- |
| main | `b5086bc` | `60e95eecd4d3f89ad61c07265cc32065f2ba827a12b25eba438b249c62df5a42` |
| head | `f046fbd521a1` (tree of the PR's commit) | `23111e614a167f7ac5e12a57e18a357487df248a874b4b43501559d122f3bc2b` |

`wf_bench --cpu 2 --reps 31 --repeat 2 --sibling-max 2 --pair` (one placement, the default build), medians after
itself:

| workload | main | head | head/main |
| --- | --- | --- | --- |
| sqlite3.c (9,507,037 B) | 8.806 ms | 8.779 ms | 0.9969 |
| Lua 33 units, one batch | 7.575 ms | 7.557 ms | 0.9976 |
| musl's 1,268 non-complex units, one batch | 24.083 ms | 23.972 ms | 0.9954 |

The after-other ratios are 0.9973, 0.9978 and 0.9971. A single placement moves Wavefront by about 1% on this
host, so these read as no change, not a speedup. No other busy process was listed as the lock was taken.

`eq.sh` (`eq.log`): both arms' 1,302 objects for those inputs (sqlite3, 1,268 musl units, 33 Lua units) are
byte-identical. Head alone compiles all 1,336 musl units, `src/complex` included, in 24.593 ms (`musl1336.txt`,
11 runs; main refuses those 68 units).

## musl's src/complex run against clang (`musl-complex/`)

`mc.sh` compiles each of musl 1.2.5's 68 `src/complex` units with `wf_gates`' musl flags; `harness.c` (clang
-O0) calls every function on 10 x 10 inputs (zeros of both signs, finite, huge, subnormal, infinities, NaN) and
prints every part with `%a`. Linked against the wavefront objects and against clang -O0's, the 6,600 output lines
match except two (`diff.txt`): `catanh` and `catanhf` of (NaN, NaN) print `-nan` where clang's print `nan`.
That NaN sign comes from the engine's existing real arithmetic: `catan`'s `x2 + t * t` on NaN operands gives
`-nan` in plain `double` code with no complex type involved, and C does not specify a NaN's sign there.

## Correctness checks in the container (not recorded here)

`wf_gates --arch native --inputs DIR` (clang 23.1.8): all nine gates pass, musl 1336/1336; the value fixtures,
`complex.c` included, match clang at every tile target.
