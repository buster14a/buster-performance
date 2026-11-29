# A vectorized loop's scalar path, as main compiles it (#3479)

[buster PR 3762](https://github.com/buster14a/buster/pull/3762) at `b4ed35b06`, on main `dc92d31a`. It follows [PR 3707](https://github.com/buster14a/buster/pull/3707), whose records are in [`short-trip-overlap-guards-3479-2026-11-28`](../short-trip-overlap-guards-3479-2026-11-28). The harness and kernels come from that record.

## The change

After #3707, short calls of a vectorized loop at znver5 still ran a scalar loop that was worse than main's code for the same loop:

- **An `int` index lost its nonnegative proof.** The vector exit passes `start + trunc(vector_n)` to the scalar header. Tier 1's induction certificate can't bound its 32 bits. The scalar loop then sign-extended its index again, and the extra live value spilled. `clamp_i32` stored and reloaded `n`, and reloaded `a`, on every iteration. The trip count of a signed 32-bit induction from a nonnegative constant, tested with a nonnegative offset, is below 2^31. G now masks it, and the vector end and scalar start where the start isn't 0, to 31 bits.
- **The masked tail's mask took its shift count in `cl`.** That moved values the scalar loop reads out of `rcx`, on the short path too. With BMI2 the mask is now `bzhi(~0, remainder)`.

## Method

`harness/build.py` extends #3707's `matched-entries/build.py`. It takes any number of variants and 17 trip counts (0 to 65; `TRIPS` overrides them). Each round runs the variants in a rotating order at every kernel and trip count. Each kernel's function has the same entry address modulo 64 in every variant. Four images per target cover residues 0, 16, 32 and 48. `harness/run.sh` checks the images' hashes and runs each image once under the 9700X's lock (`exclusive.sh`), pinned to CPU 2, for 6 rounds. Before that, a verify image (`v-*`, pad 0) checks every output digest across all variants and clang -O2. Every run's digests agreed across variants and with clang at both targets.

`harness/summarize.py` computes each kernel's ratio at each trip count and residue: the median over the 6 rounds of the variant's time per call over the scalar control's in the same round. The scalar control is `--tier1-passes=-vectorize`, byte-identical between the main and candidate compilers. The geometric mean is over the 19 loops clang vectorizes, and the tables give its min..max over the four residues.

Kernel objects were compiled in a cloud container by `--tier1 --tier1-strict --tier1-report -O2 -ffp-contract=off -march=TARGET -ffreestanding` (the candidate with `--verify` in round 3). `objects/sha256.txt` lists their hashes. The images were linked there and shipped; `run.sh` checks their hashes.

## Rounds

- **Round 1** (`results/r1.tar.xz`, `summary-r1.txt`), on #3707's head `b25a9054`:
  - `base` is #3707's head.
  - `candA` is this change.
  - `candB` lays the scalar loop out before G (a layout hack in `harness/experiments.patch`, `BUSTER_HACK_LAYOUT=1`).
  - `candC` is `candB` without #2819's leaf rule (`BUSTER_HACK_NOLEAF=1`).
- **Round 2** (`results/r2.tar.xz`, `summary-r2.txt`), trips 0 to 15:
  - `candA` again.
  - `candZ` is `candA` with each of its 19 `vzeroupper`s replaced by a 3-byte NOP. It is valid only below 16 elements, where no 512-bit instruction runs.
  - `candE` is `candA` without the leaf rule.
- **Round 3** (`results/r3.tar.xz`, `summary-r3.txt`), on main `dc92d31a`, which includes #3707 and the allocator changes #3631 and #3726:
  - `main`.
  - `cand`, this change.

## Rounds 1 and 2: the change and the rejected alternatives

The geometric mean at znver5 (min..max over residues), from `summary-r1.txt`:

| n | `base` (#3707) | `candA` | `candB` (layout) | `candC` (layout, no leaf rule) |
| --- | ---: | ---: | ---: | ---: |
| 0 | 1.001..1.021 | 0.997..1.012 | 1.003..1.014 | 1.003..1.007 |
| 1 | 1.031..1.048 | 1.011..1.030 | 1.069..1.071 | 1.069..1.071 |
| 2 | 1.025..1.038 | 1.018..1.022 | 1.058..1.074 | 1.059..1.070 |
| 3 | 1.014..1.026 | 1.001..1.009 | 1.041..1.061 | 1.040..1.056 |
| 7 | 0.892..0.930 | 0.877..0.910 | 0.898..0.904 | 0.898..0.908 |
| 15 | 0.728..0.791 | 0.718..0.774 | 0.725..0.749 | 0.733..0.758 |
| 64 | 0.188..0.203 | 0.187..0.202 | 0.191..0.201 | 0.191..0.202 |

- **This change (`candA`).** Per kernel, `clamp_i32` at n = 7–15 goes from 1.24–1.36 to 1.05–1.08 of scalar. `add_i32` at n = 1–9 goes from 1.04–1.08 to 1.00. At x86-64 all 25 functions are the same instruction for instruction: none of its six vectorized loops has an `int` index, and it has no masked tail. Its rows match `base` within 0.01.
- **The scalar loop first (`candB`, `candC`).** With the scalar loop laid out first, every kernel's scalar loop is main's, but the short path takes two branches (`jae G; jmp header`) instead of one (`jl header`). That costs one cycle, 7–10% at n = 1–3, on most kernels. Any layout that puts the scalar loop first pays it.
- **`vzeroupper` (`candZ`).** `candZ` matches `candA` within 0.1% at every trip count (`summary-r2.txt`).
- **The leaf rule (`candE`).** Without #2819's rule, `clamp_i32` runs at scalar speed at n ≤ 5, since its spills are all in G. But `stencil3_u8` and `matmul_f32` lose at n ≥ 8, because their plain allocation spills inside a loop. In `candA`'s layout, `clamp_i32`'s plain allocation spills inside its scalar loop too: `n` waits in its slot (#2768).

What `candA` leaves at n = 1–2 is Tier 1's allocator, in `aos_sum`, `count_eq_u8`, `rgb_to_gray` and `clamp_i32`:

- The scalar loop is rotated, its body before its header, and laid out after the vector blocks. `tier1_cfg_anchors` gives that body no anchor, so the header's phis take the vector side's registers. The short edge then moves values, and its `jb header` becomes `jae G; mov ...; jmp header`. `aos_sum` swaps two values through `r11` there. `count_eq_u8` moves `i`'s zero from `rdx` to `rax`.
- `rgb_to_gray`'s `n` waits in its slot in the scalar loop (#2768): G spilled it, so the loop stores and reloads it every iteration.
- The leaf rule's six pushes in `clamp_i32`.

## Round 3

Round 3, on current main with the 8 KB means, is still running on the 9700X. Its results follow in a later commit.
