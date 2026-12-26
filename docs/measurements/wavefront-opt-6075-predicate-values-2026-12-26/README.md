# Avoid testing a comparison twice

For [buster#6075](https://github.com/buster14a/buster/issues/6075), 26 December 2026. Comparing [main](https://github.com/buster14a/buster/commit/64f3782a4e04f185cc39c6ec90ffc563e1651b24) (b64) with [the predicate change](https://github.com/buster14a/buster/commit/88abff206a0981eecbb5809171ae309a2f522993) (t5). Both compile the programs at `-O2` and have the same baseline for the optimizer itself. These are independent of [the short-circuit change](../wavefront-opt-6075-branch-exits-2026-12-26). Do not add the two speedups.

**Lua improves 2.15% by speedup, with fewer instructions in all five scripts.** Of the other programs zlib is a small but consistent win. The individual changes on the other four are small compared with the variation across placements. The six programs have smaller linked `.text`. Compiler work decreases slightly at the back end. The whole-compile results are separate.

[Reproduce](REPRODUCE.md) · [Raw wall and counter samples](time) · [Assembly](assembly) · [Instruction counts](counts) · [Checks](checks) · [Compile throughput](sweep)

## Whole programs on the Ryzen 7 9700X

CPU 2 under the shared lock. Four fresh runs per arm and workload in each layout, reversed and rotated order. Times take the median in each layout and the geometric mean across layouts. Lua adds the five script medians in each layout. Size is linked `.text` at placement zero. The first table divides main time by t5 time. Changes in the second table give t5 relative to main. Full [absolute hardware counts](time/turn5.programs.tsv) and [individual layout measurements](time/turn5.layouts.tsv) include the additional loop-order experiment r5 for transparency. That experiment is outside the proposed change.

| Program | main ms | t5 ms | Speedup | Faster layouts | Worst time change | main bytes | t5 bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| SQLite | 292.66 | 292.44 | 1.0008× | 6/8 | +0.66% | 975770 | 974090 |
| Lua | 235.83 | 230.86 | 1.0215× | 8/8 | -1.06% | 227863 | 226007 |
| bzip2 | 67.94 | 67.86 | 1.0011× | 5/8 | +0.80% | 77120 | 76992 |
| zlib | 103.49 | 102.94 | 1.0053× | 8/8 | -0.25% | 76355 | 76339 |
| radbin | 151.55 | 151.05 | 1.0033× | 5/8 | +1.26% | 639881 | 638873 |
| lnk | 481.96 | 479.98 | 1.0041× | 5/8 | +1.44% | 1451289 | 1444377 |

The equal-program geometric mean is **1.0060×**. The layout means range from 1.0024× to 1.0090×, improving in all eight layouts.

| Program or script | Wall time | Cycles | Instructions | Branches | Branch misses | Worst time change |
|---|---:|---:|---:|---:|---:|---:|
| SQLite | -0.08% | -0.07% | -0.38% | +0.00% | +0.23% | +0.66% |
| Lua | -2.11% | -2.20% | -2.37% | -0.16% | +0.82% | -1.06% |
| bzip2 | -0.11% | -0.19% | -0.07% | +0.00% | +0.04% | +0.80% |
| zlib | -0.53% | -0.52% | -0.06% | +0.00% | -0.01% | -0.25% |
| radbin | -0.33% | -0.36% | -0.85% | +0.00% | +0.10% | +1.26% |
| lnk | -0.41% | -0.40% | -0.96% | +0.00% | -0.66% | +1.44% |
| arithmetic | -1.18% | -1.24% | -1.47% | +0.00% | -0.08% | -0.44% |
| calls | -1.13% | -1.18% | -1.71% | +0.00% | -0.02% | -0.48% |
| closures | -3.32% | -3.43% | -2.82% | -0.45% | +1.92% | -1.13% |
| strings | -0.53% | -0.58% | -2.41% | -0.13% | +1.34% | +3.92% |
| tables | -2.95% | -3.08% | -2.96% | -0.00% | -1.12% | +0.62% |
| Mean | -0.60% | -0.63% | -0.78% | -0.03% | +0.09% | -0.24% |

For the following comparisons each ratio divides t5 elapsed time by the reference compiler’s. The references come from the separate [six-arm campaign](../wavefront-opt-6075-branch-exits-2026-12-26/time/p1.programs.tsv) with the same workloads, inputs, ISA, flags, libraries and eight layouts on CPU 2. They were measured in different lock holds and serve as context. The same compiler sources for the measured path give the same baseline linked code on these inputs. The column headings give the optimization level.

| Program | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 |
|---|---:|---:|---:|---:|
| SQLite | 1.3649× | 1.3553× | 1.3533× | 1.3505× |
| Lua | 1.3659× | 1.4006× | 1.4048× | 1.3929× |
| bzip2 | 1.1049× | 1.1646× | 1.0984× | 1.1381× |
| zlib | 1.2482× | 1.2083× | 1.2312× | 1.2423× |
| radbin | 2.0828× | 1.7842× | 2.0835× | 2.0006× |
| lnk | 1.6369× | 1.5553× | 1.6688× | 1.6109× |
| Mean | 1.4359× | 1.3963× | 1.4406× | 1.4306× |

The worst individual script case is strings, 3.92% slower at its least favorable placement. Lua’s branch misses increase despite the reduction in instructions. Both RAD tools still have larger absolute gaps than SQLite or Lua. The division sequences below illustrate one remaining difference with Clang.

## Why this helps

B1 can return the original one-bit condition for `(int)bit != 0` and `(int)bit == 1`. The two opposite tests need its complement. Unary `!` needs the same complement. A new comparison keeps the original operands and flags and uses the complementary predicate. DCE erases a comparison or extension only if it has no other use. The rule checks adjacent draft rows so a predicate tested again after a call does not require the comparison's operands to stay live across it. A more permissive prototype did that in [f5](kit/pred-min.c) and was discarded.

Here is the hot divisor check in `luaV_execute`, immediately before a signed remainder. The original `cmp` at 437be4 lies at an address sampled 42 times in the [main user-cycle profile](../wavefront-opt-6075-branch-exits-2026-12-26/profile/). The compiler can use the flags it already set. The stack loads and the cost of the division remain.

```asm
; b64
437be0  lea    r10,[r9+0x1]
437be4  cmp    r10,0x1
437be8  setbe  r10b
437bec  movzx  r11d,r10b
437bf0  test   r11d,r11d
437bf3  jne    437c23

; t5
4374ef  lea    r10,[r9+0x1]
4374f3  cmp    r10,0x1
4374f7  jbe    437527

; GCC -O2
42c59e  lea    rdx,[rdi+0x1]
42c5a2  cmp    rdx,0x1
42c5a6  jbe    42cf25

; Clang -O2, a further choice of divider width
42ed06  mov    rdx,rax
42ed09  or     rdx,rcx
42ed0c  shr    rdx,0x20
42ed10  je     42edc0
42ed16  cqo
42ed18  idiv   rcx
```

[Main](assembly/b64.lua-divisions) · [t5](assembly/t5.lua-divisions) · [GCC](assembly/gcc2.lua-divisions) · [Clang](assembly/clang2.lua-divisions). The adjacent `setcc / movzx / test / jcc` instructions run 6.98 million times on Lua arithmetic on main. The sequence disappears from that workload, with 21.02 million fewer instructions in the executable. The five scripts together lose roughly 30 million of those sequences. SQLite goes from 4.70 million to 0.38 million. These are [instrumented counts](counts), with no timings taken from Callgrind. Sequences with no extension still remain, including 3.75 million in the Lua strings script. Closures has more of them, 1.12 million versus 0.62 million. In arithmetic the stack-source count stays at 121.29 million.

For floating operands the unordered result must also change. The [small examples](assembly/t5-min.asm) give `ucomisd xmm0,xmm1 / jne / jnp` for `!(x == 5.0)`. Unordered sets both ZF and PF, so neither branch is taken and the code calls the function. Equality sets ZF and clears PF, skipping the call. The [original](assembly/b64-min.asm) computed a bit and XORed it with one. Both integer signednesses have their own complement tables.

## Kernels

The 28 array loops and 14 track-two rows are [reported separately](time/turn5.kernels.tsv). All 16 pairs of linked array and track-two executables have matching SHA-256 digests at the eight corresponding placements, see [manifest](time/programs-turn5.tsv). Four placements (0, 2, 5 and 7), two repeats, gave a geometric mean of 1.0008× and a worst kernel of 0.9648× for max_i32. This comparison of identical code indicates the noise for short tests. No kernel gain is attributed to the change.

## Compiler work

The B1 and B2 test drivers give the following counts on the verified modules. B1's hot code takes 23,524 bytes, under the 24,576-byte limit. [B1 before](compiler/b1-base), [B1 after](compiler/b1-t5), [B2 before](../wavefront-opt-6075-branch-exits-2026-12-26/compiler/b2-stat), [B2 after](compiler/b2-t5).

| Input | Rows | Physical operations | Spill stores | Reloads | Folded reloads |
|---|---:|---:|---:|---:|---:|
| sqlite3.c | 276829 → 276636 | 221552 → 221052 | 4186 → 4186 | 9631 → 9628 | 551 → 551 |
| lvm.c | 17311 → 17256 | 8998 → 8859 | 145 → 145 | 205 → 205 | 27 → 27 |
| raddbg_main.c | 980304 → 979170 | 685879 → 681976 | 10346 → 10286 | 13672 → 13623 | 1821 → 1779 |

## Correctness

The [default gate](checks/t5.gates), [TSan, Csmith, number and gen](checks/t5-more.gates), [MSan and equivalence](checks/t5-msan.gates) and [M0 checks](checks/m0-t5) passed. This includes the ABI cases, IR and B2 checks, native code, guard pages, the legality tests and Lua in three orders. All 29 [operation families](checks/t5-families) pass. Running the new test on [unchanged main](checks/t5-negative) detects six extra flips and the extra comparison. [A dedicated differential](kit/pred-diff.c) covers 121 floating pairs including NaNs and both zeros and 225 integer pairs, agreeing with Clang under UBSan and GCC on [both Buster levels](checks/diff-t5).

The additional [YARPGen run](checks/t5.yarpgen) exited nonzero. Of 1,400 seeds, 277 made no program, 13 ran out of time and 1,110 were compared. At each optimizing level 1,090 were right, 20 were known refusals and none were wrong or malformed. At -O0 seed 855 hit the alarm (exit 142). In an [isolated CPU 2 rerun](checks/yp-repeat-t5), 855 agreed at all four levels. The six seeds with missing expected refusals (86, 108, 749, 926, 979 and 1391) each reproduced all four listed refusals. Each one-seed refusal run exits 1 because the harness also requires at least one right -O2 program. The remaining seven timeouts were not compared. No known list was changed.

## Cold compilation

The [original owner and manifest](sweep) identify the ongoing eight-project sweep. [Retrieval instructions](../wavefront-opt-5520-handoff-2026-12-26/README.md#collect-a-running-sweep-from-another-checkout) use run label `t5`. The generated-code and compiler-work results above do not establish cold speed or a gate decision.
