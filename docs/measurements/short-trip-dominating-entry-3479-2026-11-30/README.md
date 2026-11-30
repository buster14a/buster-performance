# A loop's entry places from its dominator (#3479)

[buster PR 3782](https://github.com/buster14a/buster/pull/3782) at `94400a06`, on main `df6b139e`. It follows [PR 3762](https://github.com/buster14a/buster/pull/3762), whose record [`short-trip-scalar-path-3479-2026-11-29`](../short-trip-scalar-path-3479-2026-11-29) left cause (1) to the allocator: the rotated scalar body has no anchor, so the scalar header's phis take the vector side's registers. The harness comes from that record.

## The change

#2834's rule (`tier1_cfg_body_hints`) gives a phi's first range, laid out before its header, an operand's register at the exit of the header's nearest predecessor in layout that ends before the range. A vectorized loop's scalar header has two such predecessors:

- the trip test, which dominates it and which a short call takes straight to the header;
- the vector exit, laid out nearer.

The phis took the vector exit's registers, so the trip test's edge had to move the values. That edge is critical, so its moves needed a block of their own: `jb header` became `jae G; mov ...; jmp header`. `tier1_cfg_anchors` now also gives each block's dominating predecessor, and the rule takes it first. `aos_sum`'s short path, for example:

```
main:  cmp rsi,8; jae G; mov r11,rcx; mov rcx,rax; mov rax,r11; jmp header
now:   cmp rsi,8; jb header
```

The vector exit, whose only successor is the header, swaps the two values at its end instead, once a call.

## Method

As #3762's record, with `harness/build.py` and `harness/run.sh` unchanged but for the lock's owner:

- **Images.** Each kernel's function has the same entry address modulo 64 in every variant. Four images per target cover residues 0, 16, 32 and 48.
- **Runs.** Each image is one locked run on CPU 2. Every output digest matched across variants and clang -O2 at both targets, in every run.
- **Ratios.** `harness/summarize.py` takes the median over rounds of a variant's time over the scalar control's in the same round (`--tier1-passes=-vectorize`), then the geometric mean over the 19 loops clang vectorizes, min..max over residues. `harness/perk.py` prints a kernel's ratio per residue.
- **Objects.** Compiled in a cloud container by `--tier1 --tier1-strict -O2 -ffp-contract=off -march=TARGET -ffreestanding` (`objects/sha256.txt`).

Variants:

- `main`: main `df6b139e`.
- `cand`: this change. Its objects are the same bytes as the experiment compiler's `X3479=1`, which `results/r1` ran.
- `candR`: `cand` with the scalar body's range of a value read in the loop given that value's first register (`X3479=33`, `experiments/experiments.patch`). It is not in the PR.
- `candL`: `cand` without #2819's leaf rule (`X3479=129`).
- `scalar`: the control, the same bytes from either compiler.

Rounds:

- **Round 1** (`results/r1.tar.xz`, `summary-r1.txt`): `main` and `cand`, 17 trip counts from 0 to 65, 6 rounds.
- **Round 2** (`results/r2.tar.xz`, `summary-r2.txt`, `per-kernel-r2.txt`): all five variants, trip counts 0 to 17, 10 rounds.

## Short calls

Round 2, the geometric mean over the 19 loops (min..max over residues):

| n | znver5 `main` | znver5 `cand` | `candR` | `candL` | x86-64 `main` | x86-64 `cand` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0.998..1.018 | 1.002..1.007 | 1.000..1.004 | 1.000..1.003 | 1.001..1.006 | 1.001..1.006 |
| 1 | 1.014..1.036 | 0.992..1.014 | 0.992..1.014 | 0.993..1.011 | 1.009..1.017 | 0.993..1.005 |
| 2 | 1.018..1.023 | 0.998..1.003 | 0.998..1.003 | 0.999..1.003 | 1.012..1.017 | 0.996..1.005 |
| 3 | 0.998..1.009 | 0.984..0.998 | 0.984..0.992 | 0.986..1.003 | 1.008..1.022 | 0.995..1.008 |
| 4 | 0.950..0.974 | 0.939..0.964 | 0.934..0.962 | 0.941..0.975 | 0.973..0.989 | 0.970..0.983 |
| 7 | 0.869..0.904 | 0.861..0.895 | 0.857..0.893 | 0.873..0.932 | 0.956..1.002 | 0.964..0.995 |
| 15 | 0.710..0.763 | 0.714..0.762 | 0.713..0.757 | 0.733..0.773 | 0.880..0.932 | 0.882..0.925 |
| 16 | 0.474..0.506 | 0.474..0.500 | 0.474..0.501 | 0.476..0.502 | 0.815..0.858 | 0.815..0.860 |

- **At scalar speed now.** `aos_sum`, `i32_to_f32` and `saxpy_f32` at znver5, and `i32_to_f32` and `fill_u32` at x86-64, run at the scalar loop's speed at every short trip count. Before, they ran 5% to 10% slower.
- **The vector path.** Round 1 runs to n = 65. Averaged over the residues, `cand` over `main` at n ≥ 16 is:
  - `aos_sum` 0.93–0.99, `i32_to_f32` 0.95–0.97, `saxpy_f32` 0.96–1.02;
  - `count_eq_u8` 1.05, from residue 48 alone, where `main`'s own time is 0.77 of scalar against 0.85 at the other three. #3762's record found that function's speed moves with its image's layout;
  - every other kernel within 1.5%.

What `cand` leaves at znver5 (`per-kernel-r2.txt`):

- **`rgb_to_gray`, n = 3–5: 1.03 to 1.16 of scalar.** Its scalar body doesn't read `n`, which the trip test keeps in `rdx` and G spilled. The body's range rests in the slot (#2768's idle rule), and each iteration stores `n` there and reloads it for the header's test. `candR` keeps it in `rdx`, and the kernel is 0.97–1.04 at n = 3 and 1.00–1.02 at n = 4. Every rule that does this cost something elsewhere ("Callgrind" below).
- **`clamp_i32`, n = 7–15: 1.04–1.06 at every residue, and `stencil3_u8`, n = 7–15: up to 1.22 at one residue.** Their code is `main`'s, and the scalar loop is the control's instruction for instruction. `candL` drops the leaf rule's six pushes. `clamp_i32` runs as before, and `stencil3_u8`, `blend_u8` and `matmul_f32`, whose plain allocations spill inside their loops, run at up to 1.57, 2.35 and 2.62 times scalar at n ≤ 17, against `cand`'s 1.22, 1.10 and 1.44. The pushes are not the cause.
- **`count_eq_u8` at residue 16: 1.10 at n = 1–2.** The same as `main` there.

## 8 KB

`full/run-full.sh` runs #3762's 8 KB harness (`../short-trip-scalar-path-3479-2026-11-29/full/harness.c`, by clang -O2) with the kernels' object at 0, 16, 32 and 48 bytes past a 64-byte boundary. It covers `main`, `cand` and clang at both targets. Each of three rounds is one locked run of all 24 images, the side first rotating. Every output agreed with clang's. `full/summarize-full.py` takes the median of each kernel's time per element over the rounds, and the geometric mean over the 19 loops of a side's time over clang's (`full/summary.txt`; it reproduces #3762's record's figures from that record's data):

| | 0 | 16 | 32 | 48 | each kernel's median over placements |
| --- | ---: | ---: | ---: | ---: | ---: |
| znver5 `main` / clang | 1.3004 | 1.2808 | 1.2693 | 1.2944 | 1.2711 |
| znver5 `cand` / clang | 1.2904 | 1.2866 | 1.2741 | 1.2612 | 1.2734 |
| x86-64 `main` / clang | 1.9788 | 1.9631 | 2.0408 | 1.9716 | 1.9899 |
| x86-64 `cand` / clang | 1.9831 | 1.9801 | 2.0436 | 1.9691 | 1.9993 |

The issue's targets are 1.32 and 2.04; at x86-64's placement 32 `main` is past it too, as #3762's record found.

Five kernels' `cand` / `main` over the placements is off by more than 3%. Three of them switch between two states from run to run, the same image in either state:

- `max_i32` and `add_i32` at znver5 have the same code at the same address in `main` and `cand`. `max_i32` reads 0.0121 or 0.0145 ns per element, `add_i32` 0.0139 or about 0.016, and both sides show both values.
- `fill_u32` at x86-64 reads 0.050 or 0.057, on both sides.

With three rounds the median takes whichever state two rounds hit.

The other two switch by placement, every round alike. Each has a vector loop of the same instructions a few bytes earlier, since its entry is one instruction shorter:

- `copy_u8` at x86-64 reads 0.0127 or 0.0145. `main` is slow at placement 16, `cand` at 16 and 32.
- `aos_sum` at znver5 reads 0.052 or 0.057. `main` is slow at 0 and 48, `cand` at 0 only.

## speedtest1 and Lua at znver5

`programs/run-progs.sh` runs speedtest1 (`--size 5`, testset mix1) and Lua 5.4.8's five scripts. They are built by `main` and `cand` with `--tier1 --lanes 1 -march=znver5` (#1189's flags), linked by clang with a pad object of 0 to 112 bytes past a 128-byte boundary first: 8 placements. Each of 8 rounds is one locked run of every placement and both sides, the side first alternating. `perf stat` counts user instructions and cycles on CPU 2. Every Lua run printed the same output, and both speedtest1 builds give the verification hash (checked in the cloud container).

`programs/summary.txt` (`summarize-progs.py`): the median cycles over rounds at each placement, as 100 ln(`cand` / `main`):

| Workload | instructions `main` → `cand` | mean | range | `cand` slower at |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 2,328.71 M → 2,328.63 M | −0.03 | −0.68..+0.52 | 4 of 8 |
| Lua tables | 887.78 M, the same | −0.11 | −1.36..+0.87 | 4 of 8 |
| Lua arithmetic | 891.91 M, the same | −0.46 | −3.45..+0.56 | 3 of 8 |
| Lua calls | 495.58 M, the same | +0.49 | −1.40..+3.94 | 3 of 8 |
| Lua strings | 973.54 M, the same | +0.20 | −0.87..+0.90 | 5 of 8 |
| Lua closures | 1,288.14 M, the same | +0.41 | −2.95..+6.71 | 4 of 8 |

At znver5 the change touches four of speedtest1's functions and two of Lua's (below); the cycles move with placement, not with it.

## Callgrind

`callgrind/`: speedtest1 (`--size 5`, testset mix1) and Lua's five scripts. They are built at baseline x86-64 by #1189's recipe (`build-progs.sh`) and counted by `run-progs.sh`, so the totals are user instructions. `totals.txt` has every variant; `main-vs-*.txt` give the totals and each function that moved by 0.05 M or more. Every speedtest1 gave its verification hash, and every Lua run printed main's output.

| Variant | speedtest1 | Lua's five scripts |
| --- | ---: | ---: |
| main `df6b139e` | 2,376.24 M | 4,491.33 M |
| `x1`: this change | 2,376.16 M (−0.003%) | 4,491.37 M |
| `x17`: and any idle range takes its value's first register where it is free | 2,377.41 M (+0.049%) | 4,495.01 M |
| `x33`: and, instead, a rotated body's range of a value read in the loop | 2,377.45 M (+0.051%) | 4,496.43 M |
| `x97`: `x33` for values the header reads, in loops without calls | 2,377.00 M (+0.032%) | 4,494.36 M |
| `xr`: and only two-block loops (`experiments/two-block-rule.patch`) | 2,376.18 M (−0.002%) | 4,491.37 M |

`x1`'s Lua objects are the same bytes as main's; its Lua figures move by 30 K on `tables`, which identical binaries do from run to run. It changes three of speedtest1's functions, each shorter: `whereLoopAddBtree` (−17 instructions; −0.079 M executed), `patternCompare` (−9) and `sqlite3_randomness` (−1). At znver5 (`-march=znver5`, compiled, not run), it changes `sqlite3VdbeExec` (−2), `patternCompare`, `whereLoopAddBtree` and `sqlite3ParseUri` (±0) in speedtest1's unit, and `luaD_reallocstack` and `luaS_newudata` (−1 each) in Lua.

The `candR` rules cost elsewhere:

- `x17`: `balance_nonroot` +3.76 M and `str_gsub` +3.79 M.
- `x33`: `str_gsub` +5.06 M, with stack slots added around its calls.
- `x97`: `str_gsub` +2.99 M.
- `xr` is neutral by count, but changes 30 of speedtest1's functions. At znver5 it adds two swaps through `r11` to `sqlite3VdbeExec`, around a doubling loop.

None is in the PR.

## Experiments

`experiments/experiments.patch` is the switchboard all the variants came from, on main `df6b139e`. `X3479` is a bit mask:

- 1: this change;
- 2: a rotated body anchored at its header's dominator. It changes no kernel: in `rgb_to_gray` the trip test's range continues through G, which spilled `n`, so its exit names the slot;
- 4: the leaf rule only where a spilled value rests in a loop. It changes no kernel: `clamp_i32`'s plain allocation keeps values in their slots through the vector loop;
- 16, 32, 64: the `candR` rules above;
- 128: no leaf rule.

`BUSTER_DEBUG_3479=1` prints each allocation's blocks, phis and intervals with their hints and fragments. `BUSTER_DEBUG_3479W=1` prints the scan's waiting decisions, choices and evictions. A post-allocation pass, which gave a resting range a register free across it whose neighbours held its value there, found none in `rgb_to_gray`: with `n` out of the body, its temporaries took `rdx`. It isn't in the patch.
