# A loop's room for its entry's places, and a leaf's saves for its loops (#3479)

[buster PR 3799](https://github.com/buster14a/buster/pull/3799) at `aa9feb6b`, on main `3bb011a9`. It follows [PR 3782](https://github.com/buster14a/buster/pull/3782) and its record [`short-trip-dominating-entry-3479-2026-11-30`](../short-trip-dominating-entry-3479-2026-11-30), whose harness this uses. `main` below is `3bb011a9`, which includes #3782.

## Causes, from counters (`probe/`)

`probe/build_probe.py` is the short-call harness's `build.py` with a probe mode added: `bench-R probe KERNEL N REPS VARIANT` calls one variant's kernel REPS times. Each kernel's entry is at the same residue modulo 64 in every variant. `probe/run-probe.sh` runs `perf stat` on the 9700X under the lock, on CPU 2, with these counters:

- cycles and instructions;
- `ex_ret_brn_misp`;
- `de_no_dispatch_per_slot.no_ops_from_frontend` and `.backend_stalls`.

It covers eight kernel and trip-count pairs at four residues, three rounds.

Variants (`probe/objects.sha256`):

- `scalar`: the control (`--tier1-passes=-vectorize`).
- `main`.
- `nl`: #3782's experiment compiler with `X3479=161`, which keeps `n` in its register through a rotated body and has no leaf rule. For `clamp_i32`, its short path and scalar loop are then the control's.
- `nopush`: `main` with `clamp_i32`'s and `stencil3_u8`'s pushes, pops and `vzeroupper` replaced by NOPs (`probe/nop.py`). It is valid below 16 elements only, and its NOPs still take front-end slots.
- `candR`: `X3479=33`, `n` in its register with the leaf rule.

`probe/summary.txt` has cycles a call, each as a ratio to scalar, with instructions, mispredictions and front-end and back-end slots a call:

| Kernel, n | `main` / scalar over residues | the variant without the cause |
| --- | ---: | ---: |
| `clamp_i32`, 8 | 1.10–1.19 | `nl` 0.99–1.06 |
| `clamp_i32`, 3 | 1.03–1.18 | `nl` 0.93–1.05 |
| `stencil3_u8`, 8 | 1.02–1.05 | `nl` 1.00–1.02 |
| `rgb_to_gray`, 3 | 1.09–1.15 | `candR` 0.96–1.02 |
| `rgb_to_gray`, 4 | 1.00–1.26 | `candR` 0.99–1.01 |

- **`nopush`.** It is slower than `main`, because its NOPs still take front-end slots. So the pushes' cost shows only where the code without them is compiled (`nl`).
- **`blend_u8`.** Its 12 extra instructions a call are its six pushes and pops: 1.07–1.14 of scalar at n = 8.
- **`matmul_f32` and `count_eq_u8`.** They move with placement in both `main` and the control, 0.81–1.34 and 1.00–1.33 at the four residues. Their front-end slots go to whichever of the two misplaces its loop.

## The change

- **Room** (`tier1_cfg_loop_entries`). A loop body laid out before its header, with no anchor, used to rest a value the loop reads in the slot the vector guard spilled it to. It now keeps that value where the header's dominating predecessor has it, where the loop has room for every value it holds. "Room" counts against `room_registers`, the registers every problem over these intervals has.
- **A leaf's saves** (`tier1_emit_cfg_leaf`). #2819's callee-saved allocation is tried only where the plain allocation moves a spilled value inside a loop (`tier1_emit_cfg_looped_spills`). Its first allocation gives the callee-saved registers only to ranges in loops. The registers those took are then open to every range in a second allocation, taken by #2819's test.

## Short calls

`results/r3` (`summary-r3.txt`): `main` against the room rule and the leaf rule's looped-traffic test, without the loop-only first allocation. That version differs from the final only in `blend_u8` at znver5. Ten rounds, four residues, both targets, and every digest agreed with clang's. Per kernel at znver5, the ratio to scalar (min..max over residues):

| | `main` | `cand` |
| --- | ---: | ---: |
| `clamp_i32` n = 7–15 | 1.03–1.08 | 0.97–1.00 |
| `stencil3_u8` n = 7–9 | 1.05–1.23 | 1.00–1.05 |
| `rgb_to_gray` n = 3 | 1.04–1.16 | 0.98–1.04 |
| `rgb_to_gray` n = 4 | 1.04–1.10 | 1.02–1.05 |

`results/r4` (`summary-r4.txt`, `per-kernel-r4.txt`): `main` against the final compiler (`cand`), with ten rounds, four residues and both targets. Every digest agreed with clang's. The 19-loop geometric mean over scalar (min..max over residues):

| n | znver5 `main` | znver5 `cand` | x86-64 `main` | x86-64 `cand` |
| --- | ---: | ---: | ---: | ---: |
| 0 | 1.002..1.002 | 0.996..1.002 | 1.001..1.002 | 1.001..1.002 |
| 1 | 0.992..1.014 | 0.992..1.011 | 0.993..1.005 | 0.993..1.005 |
| 2 | 0.997..1.003 | 0.997..1.003 | 0.996..1.006 | 0.996..1.005 |
| 3 | 0.991..0.997 | 0.986..0.996 | 0.994..1.007 | 0.998..1.006 |
| 4 | 0.943..0.964 | 0.940..0.966 | 0.973..0.980 | 0.975..0.980 |
| 7 | 0.870..0.905 | 0.861..0.895 | 0.965..0.987 | 0.967..0.987 |
| 15 | 0.715..0.764 | 0.707..0.751 | 0.891..0.919 | 0.889..0.919 |

Per kernel at znver5:

| | `main` | `cand` |
| --- | ---: | ---: |
| `clamp_i32` n = 7–15 | 1.05–1.08 | 0.99–1.00 |
| `stencil3_u8` n = 7–9 | 1.04–1.23 | 1.00–1.09 |
| `rgb_to_gray` n = 3 | 1.04–1.14 | 0.97–1.04 |
| `rgb_to_gray` n = 4 | 1.04–1.09 | 1.04–1.05 |

`rgb_to_gray`'s code at n = 4 is round 2's `candR` instruction for instruction. That code read 1.00–1.02 in round 2 and 0.99–1.01 in the probe, where each variant runs alone. At x86-64 no kernel is 3% over scalar at every residue.

## 8 KB

`full/` (`summary.txt`): the 8 KB harness with the kernels' object at four placements, for `main`, `cand` and clang at both targets. Each of three rounds is one locked run, and every output agreed with clang's:

| | 0 | 16 | 32 | 48 | median over placements |
| --- | ---: | ---: | ---: | ---: | ---: |
| znver5 `main` / clang | 1.2848 | 1.2865 | 1.2786 | 1.2810 | 1.2700 |
| znver5 `cand` / clang | 1.2992 | 1.2942 | 1.2704 | 1.2971 | 1.2824 |
| x86-64 `main` / clang | 1.9814 | 1.9742 | 2.0436 | 1.9780 | 2.0036 |
| x86-64 `cand` / clang | 1.9820 | 1.9755 | 2.0442 | 1.9798 | 2.0063 |

The issue's targets are 1.32 and 2.04, and `main` too is past 2.04 at placement 32. At znver5 three kernels move by more than 3%:

- `max_i32` (1.098) has the same code at the same address. It reads 0.0121 or 0.0145 ns per element from run to run, as in #3782's record.
- `blend_u8` (1.032) has a vector loop of the same instructions as `main`'s, with different registers. Its time follows the loop's place, each placement steady over the rounds: `main` is 0.0247–0.0272 ns per element and `cand` 0.0255–0.0280, faster at one placement and slower at two. Its once-a-call stores and reloads around the guard cost nothing at 8 KB.
- `copy_u8` (1.033) moves between 0.0030 and 0.0032 ns per element.

## Callgrind

`callgrind/` (#1189's inputs at baseline x86-64; `totals.txt`, and `A-vs-B.txt` for each step):

| Variant | speedtest1 | Lua's five scripts |
| --- | ---: | ---: |
| `m2`: main `3bb011a9` | 2,376.18 M | 4,491.40 M |
| `y256`: the room rule | the same | the same |
| `y768`: and the looped-traffic test | the same | the same |
| `y1024`: and the loop-only first allocation, compared by looped values | −0.06 M | the same |
| `fin`: the final, compared by #2819's test | the same | the same |

At each step Lua's objects are the same bytes. The final changes four of speedtest1's functions, by at most two instructions each. Every speedtest1 gave its verification hash, and every Lua run printed main's output.

Compared by values moved in loops, the loop-only first allocation rejected `test-tier1-pipeline`'s loop of eight values past five registers. Its one save a call against several reloads an iteration lost one for one, so the final keeps #2819's test. Without the second allocation, which opens the loops' registers to every range, that loop spilled its values before the loop and reloaded them at its entry.

## speedtest1 and Lua at znver5

`programs/` (`summary.txt`), as #3782's record: eight placements, eight rounds, each round one locked run, both builds by `--tier1 --lanes 1 -march=znver5`. Lua's objects are the same bytes in both, so its rows give the setup's own spread. speedtest1's verification hash is checked:

| Workload | instructions | 100 ln(`cand` / `main`) cycles: mean | range | `cand` slower at |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 2,328.63 M, the same | −0.20 | −0.43..+0.05 | 1 of 8 |
| Lua tables | the same | +0.08 | −1.55..+1.68 | 4 of 8 |
| Lua arithmetic | the same | −0.91 | −3.33..−0.12 | 0 of 8 |
| Lua calls | the same | +0.74 | −0.08..+4.95 | 6 of 8 |
| Lua strings | the same | +0.00 | −0.77..+0.65 | 3 of 8 |
| Lua closures | the same | +0.15 | −0.61..+2.09 | 3 of 8 |

## Experiments

`experiments/loop-room-and-leaf-switches.patch` (on main `3bb011a9`) has the room rule and the looped-traffic test behind `X3479` bits 256 and 512. It also has the allocation dump (`BUSTER_DEBUG_3479`) and the traffic trace (`BUSTER_DEBUG_LEAF`). The loop-only first allocation and the final comparison came after it, and are in the PR.
