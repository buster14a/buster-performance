# Static local label addresses in Wavefront

[PR #6539](https://github.com/buster14a/buster/pull/6539) fixes [#6065](https://github.com/buster14a/buster/issues/6065). The optimizer emits static pointers once, then relocates them to the final entry points for indirect jumps. Binary IR version 5 distinguishes these relocations from the previous format.

| Comparison | Base | Head |
| --- | --- | --- |
| Revised | `9dbbb6926afef8fee1567daf70ce0c28afa4497a` | [`6f836b4da`](https://github.com/buster14a/buster/commit/6f836b4da0ca6937b25426b3c00f904a9bf1b896) |
| Integrated | [`9dbbb6926`](https://github.com/buster14a/buster/commit/9dbbb6926afef8fee1567daf70ce0c28afa4497a) | [`8347a33c3`](https://github.com/buster14a/buster/commit/8347a33c338bb8c4175055fc5f51eacc093f9fd4) |
| Initial | `05bdbfe16309204145b2e7e1260610dcf29bdbab` | `1e8cc6386b975b85728e8bf262dfd78e1982faee` |

## Binary compatibility

[The fixture](checks/v5.c) contains two functions from the older dump and a third that jumps through a static pointer. The version 4 reader built from the integrated base accepted the [initial head's dump](checks/before.log). The same reader [refused the integrated head's dump](checks/after.log) with an instruction to regenerate it. The two 1,799-byte files [differ](checks/dump-sha256) only in byte 9 (offset 8), from 4 to 5. The version 5 reader verified all three functions.

Use the same pinned Clang for all builds. In each head's tree, build `wf_opt_b1_test` as in [the optimizer guide](https://github.com/buster14a/buster/blob/8347a33c338bb8c4175055fc5f51eacc093f9fd4/docs/commands/wavefront-optimizer.md). Run `wf_opt_b1_test --file v5.c --dump-bin out.wfir -march=x86-64-v3` on the same input. Try `wf_opt_b2_test --dump out.wfir --load-only` from the integrated base and `wf_opt_b2_test --dump out.wfir --verify` from the new head. The stored v5 bytes in `wf_opt_test --ir` make the new reader execute the jump and require 42, plus the old sum and syscall results. The test also checks the text and byte-for-byte rewrite and rejection of versions 1 to 4.

## Initial pair

The [initial sweep](initial/sweep/report.md) passed after the musl retest. [Callgrind 3.24.0 profiles](initial/lua) for the initial pair show the following instruction counts. Both builds used Lua 5.4.8, the 33 units other than luac.c, `-O2 --opt-strict --opt-verify -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`, Clang's builtin headers and a filename-order `clang -no-pie *.o -lm -ldl` link. Run `valgrind --tool=callgrind ./lua tests/wavefront/lua/SCRIPT.lua` with each script. `readelf -rW lvm.o` showed 83 absolute pointers to `.text` on the head and none on the base.

| Script | Base | Head | Saved |
| --- | ---: | ---: | ---: |
| tables | 1,423,690,816 | 1,247,849,690 | 175,841,126 |
| closures | 1,637,689,727 | 1,587,888,629 | 49,801,098 |


## Generated programs on the integrated pair

Each entry is head wall time divided by base wall time. Lower is faster. The [guard](runtime/data/summary.tsv) uses medians of 25 interleaved pairs in each of three layouts. Every sample matched Clang. Limits in [#5520](https://github.com/buster14a/buster/issues/5520) are 1.01 for speedtest1 and radbin and 1.02 per Lua script.

| Workload | Layout 0 | Layout 3 | Layout 6 | Geometric mean |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 0.9991 | 0.9983 | 0.9986 | 0.9986 |
| radbin | 0.9983 | 0.9987 | 0.9960 | 0.9976 |
| arithmetic | 0.9810 | **1.0240** | **1.0239** | 1.0094 |
| calls | 0.9856 | 0.9908 | 0.9960 | 0.9908 |
| closures | 0.9695 | 0.8737 | 0.9668 | 0.9356 |
| strings | 0.9962 | 1.0169 | 0.9838 | 0.9989 |
| tables | 0.9285 | 0.8902 | 0.9251 | 0.9145 |

At layout 0, the median user instruction counts fell by **175,510,132** on tables and **49,800,178** on closures. The other two layouts were within 30 instructions of those savings. The POSIX build uses the same fixed Lua hash seed throughout. The original Callgrind comparison above used Linux features.

### Whole programs in eight layouts

The [eight-layout study](runtime/data/eight.relative.tsv) uses four pairs per layout. Time ratios are geometric means. Lua sums the five scripts in each layout. See [times and counters by layout](runtime/data/eight.layouts.tsv).

| Program | Time | User instructions |
| --- | ---: | ---: |
| speedtest1 | 1.0011 | 1.0000 |
| bzip2 | 0.9994 | 1.0000 |
| zlib | 1.0000 | 1.0000 |
| radbin | 1.0212 | 1.0000 |
| radlink | 1.0099 | 1.0000 |
| Lua | 0.9733 | 0.9616 |
| Six programs | 1.0007 | 0.9935 |

Only Lua has different [linked code](runtime/text-hashes) at matching placements. The radbin [files](runtime/manifest) were byte-identical across arms in all eight layouts, including layout 2 where times were 144.51 and 164.87 ms. The three 25-pair radbin results are all within 0.5%. Lua was faster in all eight layouts. Its arithmetic script alone averaged 1.0208 in this shorter study.

### Arithmetic and code placement

Two of three original placements exceed 1.02. The [eight fresh copies per arm](runtime/data/copies.summary.tsv) at each layout gave 0.9829, 1.0297 and 1.0226 using the ratio of the two means of file medians. Pooled median ratios were 0.9832, 1.0298 and 1.0213. Thus both high readings repeat with fresh files. The [64 further layouts](runtime/data/extra.summary.tsv) using four pairs each gave 1.0105 with a standard error of 0.22 percentage points. Twenty were above 1.02.

Removing the stack initialization moves the indirect dispatch jump 1,135 bytes earlier. A [25-pair comparison](runtime/data/shift.summary.tsv) that moves the head forward 1,136 bytes puts the jump within one byte of its original address. All three ratios are then within 1% of the original base. The converse control, moving the base to the head's page offset within one byte, still shows a 2.44% loss at layout 6. The result is sensitive to code placement. Padding shifts other instructions too, so this does not isolate a single branch as the cause.

| Layout | Head / base | Shifted head / base | Head / shifted base |
| --- | ---: | ---: | ---: |
| 0 | 0.9826 | 1.0092 | 1.0047 |
| 3 | 1.0233 | 0.9950 | 1.0109 |
| 6 | 1.0336 | 0.9965 | 1.0244 |

The [25-pair confirmation](runtime/data/wide.summary.tsv) at each of those same 64 extra layouts gave **1.0087** (standard error 0.19 percentage points). The smallest ratio was 0.9771 and the largest was 1.0349. Twenty layouts exceeded 1.02. The geometric mean for each script over the three prescribed measurements is within 1.02, and the larger test confirms a small arithmetic cost. Individual layouts can still exceed 1.02.

## Checks on the integrated pair

The [five programs, two additional cases and mixed direct and indirect entries](checks/cases-b.log) matched Clang. A [128-input comparison](checks/joins.log) agreed across Clang and the three optimization levels. The last part of the cases log shows explicit fallback for a label without code, a thread-local pointer, a label plus an offset and a label difference. The [IR test](checks/self-opt-ir-test.log) and [B1 test](checks/self-opt-b1-test.log) passed.

The [first local run](checks/gates-6539b.log) passed through the optimizer gate. The sanitized B2 execution test exceeded 120 seconds there and [again on its own](checks/gates-6539rest.log). The [remaining gates](checks/gates-6539local.log) all passed with only that timeout extended locally. QEMU was unavailable for the optional startup check on hosts without AVX-512. [Hosted PR CI](https://github.com/buster14a/buster/actions/runs/52089800828) passed with the repository timeouts.

[Csmith](checks/csmith-b.log) produced 133 comparable programs from 160 seeds. All 133 matched at O0 through O3. Twenty-six did not finish in time and one was too slow without optimization.

The [1,400-seed YARPGen command](checks/yarpgen-b.log) returned nonzero. At every optimization level 1,097 results matched and 24 refusals were expected. Clang produced no program on 277 seeds. The two remaining Clang programs exceeded five seconds, so the harness reported their eight expected refusals missing. [Direct compilation](checks/limits.log) produced the expected object size refusal for both at all levels. Giving Clang longer in [86–87](checks/pair-86.log) and [108–109](checks/pair-108.log) confirmed the two refusals and returned success. The adjacent programs are positive controls and counted only once. No wrong answers, malformed objects or new failures appeared.

## Revised optimizer

The [integrated sweep](integrated/sweep/report.md) exceeded the cold compile gate for musl at p2112. The ratio was 1.0148 with four copies and 1.0113 with eight. At [the revision](https://github.com/buster14a/buster/commit/6f836b4da0ca6937b25426b3c00f904a9bf1b896) the encoder now replaces the label indices with their final offsets after packing. The emitter skips counting jump tables when the function has too few switch cases to form one.

All 14 [default gates](checks/gates-6539c.log) passed in one run with the local B2 sanitizer timeout allowance described above. [Hosted CI](https://github.com/buster14a/buster/actions/runs/52095116805) passed at the default timeouts. The [binary dump](checks/v5-c.log) matches the integrated head's. The [unoptimized compiler object](checks/o0-c.log) matches the base byte for byte.

The [five programs and mixed cases](checks/cases-c.log) and [128 inputs](checks/joins-c.log) still match Clang. A [64-case switch in the same function as a static label table](checks/dense.c) exercises both uses of the offset array. At O2 it has three absolute label relocations, a long conditional branch and two indirect jumps. All [272 results](checks/dense.log) match Clang at O1 through O3, linked both ways.

The six programs in the runtime sections above were timed on the integrated pair. I [rebuilt](runtime/final.build) the 61 objects and 48 programs with the revised driver. [Every byte](runtime/final-comparison) was identical except for four digits of the build time in radlink's object and eight executables. The extra Lua layouts use these same unmodified Lua objects. This lets the runtime measurements stand while the compiler itself gets a new sweep.

[Csmith](checks/csmith-c.log) again matched all 133 comparable programs at all four levels. The other 27 had the same exclusions as before.

The revised YARPGen run completed in four batches ([1–350](checks/yarpgen-c-1.log), [351–700](checks/yarpgen-c-351.log), [701–1050](checks/yarpgen-c-701.log), [1051–1400](checks/yarpgen-c-1051.log)). At each of the four levels 1,097 were right, 26 had known refusals, none were wrong and none had malformed objects. Clang produced no program for the remaining 277. All four commands exited successfully with the longer Clang time limits.

### Revised compiler sweep

**The [official report](sweep/report.md) exceeded the 1% gate on one of 64 comparisons.** The compiler ran against eight corpora at eight placements on the Ryzen 7 9700X. The [manifest](sweep/manifest) and [revisions](sweep/revisions) identify the drivers, source trees and inputs.

| musl1336 at p2112 | Time ratio |
| --- | ---: |
| [First measurement](sweep/raw/p2112-musl1336.raw), four copies per build | 1.0165 |
| [Deciding retest](sweep/raw/p2112-musl1336-again.raw), eight copies per build | **1.0104** |
| Base against itself in the retest | 1.0012 |
| Mean across eight musl placements | 0.9981 |

The retest used 25 rounds. The eight base copies' medians spanned 0.81%. The slowest placement determines the result, so the 0.9981 mean does not clear the gate. The other 63 ratios were at most 1.0059. GitHub [merged the reviewed head](https://github.com/buster14a/buster/commit/1e570ee17efc568b7b071835f5d5306ec1f1231b) after [merge CI passed](https://github.com/buster14a/buster/actions/runs/52100539101) and before this separate retest completed.
