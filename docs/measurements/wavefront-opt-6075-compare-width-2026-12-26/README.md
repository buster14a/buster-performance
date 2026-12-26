# Avoid widening both sides of a comparison

For [buster#6075](https://github.com/buster14a/buster/issues/6075), 26 December 2026. Comparing [main](https://github.com/buster14a/buster/commit/4f7314b1d58183e39dea8ea8f44f9f94d55a90c7) (b4f) and [the B1 change](https://github.com/buster14a/buster/commit/8bb2f530eb14941b8969744ebb588a0abb2f2728) (n6) at `-O2`. Two further commits on the branch change only the equivalence checker and its tests and guide. A final test placement and guide change puts the cases beside related examples. The [branch tip](https://github.com/buster14a/buster/commit/f56868bb7a43ee2835e000707fb5220767e96946) has the same compiler. The comparison predates #6502 on main.

**bzip2 executes 5.36% fewer instructions and improves 1.0254×.** zlib executes 3.44% fewer and improves 1.0059×. Both win at all eight placements. SQLite and Lua are effectively flat, with one large Lua slowdown investigated below. Buster still trails the reference compilers.

[Reproduce](REPRODUCE.md) · [Raw samples](time) · [Assembly](assembly) · [Dynamic counts](counts) · [Checks](checks) · [Cold compiles](sweep)

## Whole programs

The whole-program experiment used the earlier names b64 and n1. The [hashes](time/text.tsv) confirm that the linked code for every program and layout matches b4f and n6 respectively, 64 of 64 in each case including the kernel suites. Seven of the eight sets also match as entire files. In lnk the file hash varies with a build clock string outside the code. Compile throughput uses b4f and n6 directly.

The Ryzen 7 9700X ran these on CPU 2 under the shared lock. Four fresh runs per arm and workload at eight placements, rotating and reversing the arms. Compare the median of the four in each layout, then take the geometric mean over the layouts. Lua adds five script medians in each layout. Each program gets the same weight. Size is linked `.text` at layout zero. Time includes process startup. Every run checks the result, including the SQLite `speedtest1 --verify` digest, the PDB and RDI files and external decompression. See [times and counters](time/width.programs.tsv) and [layouts](time/width.layouts.tsv). The first table divides b64 wall time by n1 wall time. The changes in the second table give n1 relative to b64.

| Program | main ms | n1 ms | Speedup | Faster layouts | Worst time change | main bytes | n1 bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| SQLite | 292.64 | 292.70 | 0.9998× | 2/8 | +0.73% | 975770 | 975418 |
| Lua | 236.10 | 236.08 | 1.0001× | 6/8 | +3.37% | 227863 | 227863 |
| bzip2 | 68.01 | 66.33 | 1.0254× | 8/8 | -1.40% | 77120 | 76560 |
| zlib | 103.53 | 102.92 | 1.0059× | 8/8 | -0.21% | 76355 | 76355 |
| radbin | 151.51 | 151.24 | 1.0018× | 5/8 | +1.40% | 639881 | 639785 |
| lnk | 486.87 | 481.20 | 1.0118× | 6/8 | +1.52% | 1451289 | 1450841 |

The equal-program geometric mean is **1.0074×**. The layout means range from 0.9993× to 1.0131×, improving in seven of eight layouts.

| Program or script | Wall time | Cycles | Instructions | Branches | Branch misses | Worst time change |
|---|---:|---:|---:|---:|---:|---:|
| SQLite | +0.02% | +0.01% | -0.07% | +0.00% | +0.05% | +0.73% |
| Lua | -0.01% | +0.02% | +0.00% | +0.00% | -0.54% | +3.37% |
| bzip2 | -2.48% | -2.48% | -5.36% | +0.00% | +0.27% | -1.40% |
| zlib | -0.59% | -0.60% | -3.44% | -9.98% | -0.30% | -0.21% |
| radbin | -0.18% | -0.11% | -0.02% | +0.00% | -0.38% | +1.40% |
| lnk | -1.17% | -1.32% | -0.10% | +0.00% | +0.19% | +1.52% |
| arithmetic | -0.00% | +0.04% | +0.00% | +0.00% | +0.74% | +0.25% |
| calls | -0.15% | -0.18% | +0.00% | +0.00% | +0.00% | +1.33% |
| closures | +1.10% | +1.18% | +0.00% | +0.00% | -0.71% | +11.89% |
| strings | +0.14% | +0.13% | +0.00% | +0.00% | -1.17% | +3.01% |
| tables | -1.53% | -1.55% | +0.00% | +0.00% | -0.35% | +0.40% |
| Mean | -0.74% | -0.75% | -1.52% | -1.74% | -0.12% | +0.07% |

The next table divides n1 time by each reference time. A value above one means Buster is slower. These use the same inputs, libraries, ISA and floating-point settings. The [Clang and GCC results](../wavefront-opt-6075-branch-exits-2026-12-26/time/p1.programs.tsv) come from the separate reference run.

| Program | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 |
|---|---:|---:|---:|---:|
| SQLite | 1.3661× | 1.3565× | 1.3545× | 1.3517× |
| Lua | 1.3967× | 1.4323× | 1.4366× | 1.4243× |
| bzip2 | 1.0799× | 1.1382× | 1.0735× | 1.1123× |
| zlib | 1.2480× | 1.2081× | 1.2310× | 1.2421× |
| radbin | 2.0854× | 1.7864× | 2.0862× | 2.0031× |
| lnk | 1.6410× | 1.5592× | 1.6730× | 1.6150× |
| Mean | 1.4369× | 1.3973× | 1.4416× | 1.4315× |

## Sensitivity to layout

The worst individual measurement at a fixed layout is closures at layout 4, up 11.89% at essentially unchanged instruction count. The other scripts include a 3.01% strings slowdown. [A locked repeat](time/lua-layout4.tsv) of the closures outlier, 16 runs per binary, gives 68.31 and 68.47 ms, a 0.23% slowdown. With [64 more placements](time/lua-extra.tsv), four runs apiece, closures takes 0.43% longer, worst +6.78% at layout 50. Arithmetic takes 0.07% longer and strings 0.02% less. The original outlier stays in the score. The extra layouts are a check on it. The small lnk time change relative to the instruction change also warrants caution.

Two wider experiments n4 and n5 folded comparisons with constants, including memory operands. They reached 1.0089× and 1.0102× respectively. Strings slowed 1.42% and 1.77%, losing seven placements each. n5 increased arithmetic branch misses 9.53%. I kept the simpler same-type rule. See [all four arms](time/width.relative.tsv).

## What changed in the code

B1 normally promotes both inputs to int. Each of signed char, unsigned char, signed short and unsigned short has a range wholly inside int on this target. Promotion is injective and preserves the order of every pair from the same domain. For a comparison of such a pair the original width and signedness suffice. The result is still the usual predicate. Mixed types, arithmetic and floating point take their previous paths.

In the original [bzip2 cycle sample](../wavefront-opt-6075-branch-exits-2026-12-26/profile/main.bz.symbols) `mainGtU` is one of the two hottest functions. It compares bytes and shorts for the sort. Here are the first two loads and the decision.

```asm
; main
403531  mov    eax,edi
403533  movzx  r10d,BYTE PTR [rdx+rax]
403538  mov    eax,esi
40353a  movzx  r11d,BYTE PTR [rdx+rax]
40353f  movzx  eax,r10b
403543  movzx  ebx,r11b
403547  cmp    eax,ebx
403549  jne    403d58

; n6
40350f  mov    eax,edi
403511  movzx  r10d,BYTE PTR [rdx+rax]
403516  mov    eax,esi
403518  movzx  r11d,BYTE PTR [rdx+rax]
40351d  cmp    r10b,r11b
403520  jne    403b41

; Clang -O2
404275  movzx  r10d,BYTE PTR [rdx+r10]
40427a  cmp    BYTE PTR [rdx+rax],r10b
40427e  jne    4044c0

; GCC -O2
40294a  movzx  edx,BYTE PTR [rax+rdx]
40294e  movzx  ecx,BYTE PTR [rax+rcx]
402952  cmp    dl,cl
402954  jne    402968
```

[Main](assembly/b4f.mainGtU) uses two more extensions and saves one more register than [n6](assembly/n6.mainGtU). The function shrinks from 2,143 to 1,629 bytes. [Clang](assembly/clang2.mainGtU) folds a load into the compare and [GCC](assembly/gcc2.mainGtU) shares the unequal return. They use 601 and 643 bytes. In the bzip2 executable the instrumented zero extensions fall from 120.85M to 81.64M, pushes and pops from 7.26M to 4.98M, and total instructions from 816.47M to 772.70M.

In zlib the first check in [longest_match on main](assembly/b4f.longest_match) compares the extended operands, jumps on equality, otherwise loads one and jumps away. [n6](assembly/n6.longest_match) loads one before comparing the bytes and jumps only on inequality. The whole executable executes 25.93M fewer unconditional jumps, with the same number of conditional jumps. [Counts](counts) are Callgrind instruction counts, independent of the hardware timing. The stack-source counts include locals.

## Kernels

The [42 array and track-two cases](time/wmf.kernels.tsv) have a geometric mean of 0.9938×. Worst is double matrix multiplication at 0.9195×, then single precision at 0.9206× and the 16-entry table at 0.9318×. The worst single layout of the 256-entry table is 0.5068× with 1.0004× across all eight. These are strict FP runs with contraction off. No kernel result goes into the program mean.

The two matrix functions have [identical bytes in all eight layouts](time/bodies.tsv). They move by 16 bytes at four layouts. At placements 1 and 5, `plain_matmul_f64` moves from offset 32 to 16 within a 64-byte line. The four-repeat mean there goes from about 90 to 123 ms. See [main](assembly/b4f.plain_matmul_f64) and [n6](assembly/n6.plain_matmul_f64). These slowdowns are part of the measured cost of changing the surrounding code.

I tested that placement effect in a [separate four-kernel run](time/n-places.tsv) with the odd link order. Shift the pad by 16 bytes at a time through 16 positions. At the same pad, the worst f32 matrix case takes 40.59% longer and the best takes 30.35% less. At the [same function address](time/n-pads), pairing main at k with n6 at k+1, the largest changes fall to +0.63% and −0.64%. These cross-pairs remove a placement difference and use different invocation slots. They help explain the initial loss without replacing it. The [complete table](time/nplace.tsv) uses medians of four verified runs and geometric means over placements.

| Kernel | Same pad, 16 pairs | Same address, 15 pairs | Worst extra time at same pad |
|---|---:|---:|---:|
| matmul f32 | −0.088% | −0.017% | +40.59% |
| matmul f64 | +0.008% | +0.064% | +37.63% |
| lut16 | +0.230% | +0.332% | +33.34% |
| lut256 | −0.001% | +0.075% | +98.27% |

## Compiler work

The B1 and B2 checks give these counts. On sqlite3.c the number of physical operations actually grows despite the smaller number of IR rows. The default gate reports 23,556 bytes of hot code under the 24,576-byte limit. [B1 before](compiler/b1-base) · [B1 after](compiler/b1-n6) · [B2 before](../wavefront-opt-6075-branch-exits-2026-12-26/compiler/b2-stat) · [B2 after](compiler/b2-n6).

| Input | Rows | Physical operations | Spill stores | Reloads | Folded reloads |
|---|---:|---:|---:|---:|---:|
| sqlite3.c | 276829 → 276650 | 221552 → 221591 | 4186 → 4195 | 9631 → 9632 | 551 → 569 |
| lvm.c | 17311 → 17311 | 8998 → 8998 | 145 → 145 | 205 → 205 | 27 → 27 |
| raddbg_main.c | 980304 → 979874 | 685879 → 685732 | 10346 → 10340 | 13672 → 13659 | 1821 → 1828 |

## Correctness

The [main gate](checks/n6.gates), [TSan, Csmith, number and gen](checks/n6-more.gates), [MSan](checks/n6-msan.gates) and [M0 runtime and legality checks](checks/m0-n6) passed. This includes the ABI and guard probes, interpreters, B2 execution, three link orders for Lua and the complete SQLite verification digest. The new [operation family](checks/n6final-families) checks signed and unsigned comparisons at both widths. It [fails on main](checks/n6final-negative). [All 65,536 ordered byte pairs](kit/narrow.c), short values and boundary constants agree with Clang under UBSan and GCC at both Buster levels in the [differential](checks/diff-n6).

The equivalence check initially reported [two new differences](checks/n6-msan.gates) in SQLite. The symbolic executor kept expanding calls because it could not match the two comparisons. At its inline depth limit it compared different calls at different depths as if their calling contexts matched. A [reproducer](checks/eqpairs-depth-eqtest) gives the same false alarm without the optimizer change. One checker commit [stops at that limit](checks/eqpairs-depth-eqnorm). The next recognizes order and equality through matching extensions, including signed order after zero extension. [The proof unit test](checks/n6-proof) also checks the wrong signed branch.

With the checker fixes, [Next](checks/eqnorm-n6-sqlite3BtreeNext-300000) is proved outright in 44 steps and [Count](checks/eqnorm-n6-sqlite3BtreeCount-300000) for one turn, as on main. The three-turn test still runs out of paths. [Full equivalence](checks/n6-eq.gates) passes with the same known list. [Main](checks/b4f-equivalence.gates) has 13,177 unconditional proofs, 26 listed differences and 3,090 undecided among 18,084 functions. The branch has 13,173 proofs, 26 listed differences and 3,091 undecided among 18,083. This is partial proof coverage.

The additional [YARPGen run](checks/n6.yarpgen) exited nonzero. Of 1,400 seeds, 277 made no program, 11 timed out before comparison, 1,112 were compared. At -O2 and -O3, 1,090 were right, 21 were known refusals and seed 1018 got exit 142 at both levels. The objects were identical and have 1,055,254,536 bytes of BSS. [Rerunning those objects](checks/n6-1018-rerun) under a 45-second bound gave the same checksum as Clang and the sanitizer build. The -O2 executable was retained. The -O3 object was linked again.


## Cold compilation

The [original owner and manifest](sweep) identify the ongoing eight-project sweep. [Retrieval instructions](../wavefront-opt-5520-handoff-2026-12-26/README.md#collect-a-running-sweep-from-another-checkout) use run label `n6`. The generated-code and compiler-work results above do not establish cold speed or a gate decision.
