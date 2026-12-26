# Wavefront Opt frame addresses for members, copies and fills

**[Revised results on integrated main](revised/README.md)** cover the restriction for shared computed gotos at `a96b69af5`, the Lua follow-ups and the new cold compile sweep. The original measurements below include the `calls` regression that prompted that change.

[Issue #6292](https://github.com/buster14a/buster/issues/6292) • 2026-12-26 • AMD Ryzen 7 9700X • [Reproduction and offline checks](REPRODUCE.md)

The [measured compiler](https://github.com/buster14a/buster/compare/f7c7ae062df2dae6f00dfeb1e7bdd1b482c7a701...1d9555d616663932b92af2544d2ceb1e0c1d0ed4) folds a constant member offset into a frame address. A small copy can name either frame operand directly, including a source passed on the stack. A fill can name its destination. A shared member pointer stays in the frame operands even across blocks. B2 materializes the pointer once if a reader needs the address itself.

Compared with `f7c7ae062`, the six-program speedup was **1.0108×** across eight layouts. Most of it came from RAD. All three 25-pair runtime checks passed on each workload. The unoptimized driver's [object bytes](checks/o0.log) are identical.

## Code size and instruction counts

| Object | All instructions, base → head | LEAs from RBP | Followed by another LEA through that register | Followed by a move through it | Moves through RBP |
| --- | ---: | ---: | ---: | ---: | ---: |
| `lnk.c` | 319,154 → 299,367 | 21,067 → 6,757 | 5,018 → 50 | 7,107 → 606 | 63,122 → 88,912 |
| `radbin_main.c` | 138,508 → 132,545 | 6,644 → 3,269 | 2,137 → 48 | 2,045 → 280 | 31,117 → 39,656 |
| `sqlite3.c` | 246,326 → 245,779 | 2,314 → 2,282 | 440 → 5 | 37 → 48 | 38,981 → 39,079 |
| `lvm.c` | 9,244 → 9,196 | 119 → 119 | 28 → 0 | 0 → 3 | 1,239 → 1,239 |

[Static counts](data/static.tsv) from [objdump output](kit/static-count.c) include consecutive pairs only. The issue's original counts covered nonadjacent uses too, with a different compiler. `radlink`'s linked `.text` at layout 0 shrank from 1,435,609 bytes to 1,386,201 and `radbin`'s from 627,289 to 612,201. See the [base](checks/base.build) and [head](checks/head.build) sizes and hashes for all layouts.

The [C probe](kit/frame.c) checks neighboring bytes, copies between unaligned members, and passes the copy on the stack. For 128 input patterns at each of sizes 1 through 65, 79 and 128, [base](checks/base.output) and [head](checks/head.output) matched [Clang](checks/clang.output). Compare the [old](checks/base.run64) and [new](checks/head.run64) disassembly for 64 bytes. External calls still take addresses. The optimization applies to IR copies and constant-byte fills of at most 64 bytes.

## Runtime on benchpress

Each sample ran on CPU 2 under the host's exclusive lock. [The runner](kit/runner) starts SQLite speedtest1 with `--verify --size 25`, five Lua scripts, bzip2 and zlib compression, `radbin` on a debug ELF, and `radlink` on 241 COFF objects. [The harness](kit/whole) checks outputs against [Clang 23 at -O2](checks/clang2.build) and decompresses the reference streams. Both Buster builds ran with `-O2 --opt-strict --opt-verify`. Layouts rotate link order and change the leading text pad by 528 bytes each time.

### Eight layouts, four interleaved pairs each

Wall times are geometric means across layouts of the per-layout median in milliseconds. The Lua entry sums the five medians at each layout. Speedup is base time divided by head time. The instruction and branch miss ratios are head over base. The last row gives equal weight to the six programs.

| Program | Base ms | Head ms | Speedup | Instructions | Branch misses | Faster layouts |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | 273.595 | 271.712 | 1.0069× | 0.9992 | 1.0006 | 8/8 |
| Lua | 229.713 | 229.668 | 1.0002× | 0.9999 | 0.9873 | 4/8 |
| bzip2 | 67.530 | 67.697 | 0.9975× | 0.9995 | 0.9996 | 1/8 |
| zlib | 99.723 | 99.624 | 1.0010× | 1.0000 | 1.0003 | 6/8 |
| radbin | 149.763 | 143.972 | 1.0402× | 0.9782 | 1.0302 | 8/8 |
| radlink | 474.925 | 465.800 | 1.0196× | 0.9876 | 0.9951 | 8/8 |
| Geomean | — | — | 1.0108× | 0.9940 | 1.0021 | 8/8 |

`radbin` used 2.18% fewer instructions while branch misses rose 3.02%. bzip2 ran 0.25% slower. [Even layouts](data/whole-frame-0246.tsv), [odd layouts](data/whole-frame-1357.tsv), [medians](data/frame.layouts.tsv), [programs](data/frame.programs.tsv), [ratios](data/frame.relative.tsv).

### Three placements, 25 interleaved pairs each

These are the [#5520 runtime checks](https://github.com/buster14a/buster/issues/5520). The ratios divide the median elapsed time on the head by that on the base in [layout 0](data/guard-0.tsv), [layout 3](data/guard-3.tsv) and [layout 6](data/guard-6.tsv). [Full results](data/guard.tsv) include medians for cycles and instructions.

| Workload | Layout 0 | Layout 3 | Layout 6 | Limit |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 0.9919 | 0.9913 | 0.9905 | 1.01 |
| arithmetic | 1.0052 | 0.9985 | 0.9996 | 1.02 |
| calls | 0.9982 | 1.0091 | 0.9985 | 1.02 |
| closures | 0.9847 | 0.9949 | 1.0010 | 1.02 |
| strings | 0.9823 | 1.0098 | 0.9785 | 1.02 |
| tables | 1.0049 | 0.9978 | 0.9931 | 1.02 |
| radbin | 0.9500 | 0.9566 | 0.9712 | 1.01 |

### Lua placement sensitivity

The [earlier handoff](../wavefront-opt-5520-handoff-2026-12-26/PILOTS.md) measured `tables` 14.34% slower in layout 3 on a different base. On these builds it took 0.22% less time there. A different script, `calls`, slowed down in layout 1. I repeated that layout with 16 interleaved pairs and measured four pairs each on 64 further layouts. Columns are head time divided by base time. The range is for layouts 8 through 71.

| Script | Layout 1 | Additional 64, geomean | Range |
| --- | ---: | ---: | ---: |
| calls | 1.0802 | **1.0280** | 0.9176–1.1065 |
| closures | 1.0059 | 1.0165 | 0.9725–1.0765 |
| strings | 1.0220 | 0.9974 | 0.9446–1.0431 |
| tables | 0.9996 | 0.9999 | 0.9389–1.1095 |
| arithmetic | 0.9981 | 0.9997 | 0.9458–1.0264 |

[Layout 1](data/extra-1.tsv), [8–39](data/extra-8.tsv), [40–71](data/extra-40.tsv), [layout medians](data/extra.layouts.tsv), [summary and counters](data/extra.tsv).

The 2.80% regression on `calls` across these extra layouts exceeds 2%, even though the three specified 25-pair comparisons passed. It retired almost exactly the same number of instructions (0.99999962×) and branches (1.00000001×). The [function addresses](data/lua.addresses) separate the two clusters of times. When `luaV_execute` started 32 bytes into a cache line, all 16 base layouts took less than 22.8 ms and none of the 22 head layouts did. At 48 bytes both builds always did. [Grouped data](data/positions.tsv).

For a controlled check I fixed the object order from layout 1 and linked both versions with `luaV_execute` at the [same four addresses](checks/lua.control). The [25 interleaved pairs](data/control.tsv) at each entry address gave these [time ratios](data/control.medians.tsv).

| Script | 0x412000 | 0x412010 | 0x412020 | 0x412030 | Geomean |
| --- | ---: | ---: | ---: | ---: | ---: |
| calls | 0.9973 | 1.0087 | **1.0915** | 0.9940 | 1.0221 |
| closures | 1.0564 | 0.9958 | 0.9936 | 1.0072 | 1.0130 |
| tables | 1.0153 | 1.0026 | 0.9942 | 1.0019 | 1.0034 |

The extra time at 0x412020 persists even with the same entry address. This controls the position of the function's start, while the offsets of instructions within it and other functions can still move. These results leave a real placement-dependent cost on `calls`. The compiler change does not add padding or special cases for Lua.

## Cold compile time

The [official sweep](sweep/sweep-6292/report.md) passed the 1% limit across eight corpora and eight placements on CPU 2. Times are milliseconds, averaged over the eight placements. The geomean of the eight mean head/base ratios was **0.9979**. The slowest placement was musl at p3168, **1.0098**. The C tests at p2112 first measured 1.0102. The required 25-round repeat with eight copies per build gave 1.0084, the deciding ratio.

| Corpus | Base ms | Head ms | Mean ratio | Slowest ratio | Base again / base |
| --- | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 36.049 | 36.043 | 0.9998 | 1.0032 | 1.0004 |
| shell | 10.331 | 10.313 | 0.9982 | 1.0011 | 1.0000 |
| lua33 | 18.363 | 18.370 | 1.0004 | 1.0071 | 0.9999 |
| musl1336 | 68.954 | 69.088 | 1.0020 | 1.0098 | 1.0000 |
| ctest220 | 6.068 | 6.072 | 1.0007 | 1.0084 | 0.9989 |
| raddbg | 105.885 | 105.313 | 0.9946 | 1.0019 | 1.0001 |
| radbin | 28.575 | 28.442 | 0.9953 | 0.9997 | 1.0002 |
| lnk | 48.935 | 48.551 | 0.9922 | 0.9954 | 0.9988 |

[Manifest](sweep/sweep-6292/manifest), [raw samples](sweep/sweep-6292/raw), [per placement](data/sweep-6292.pads.tsv), [per corpus](data/sweep-6292.cold.tsv). The ratio within each placement uses the mean of the per-copy after-itself medians in the order base, head, head, base. The runner bounds shorter runs against all possible completions of 25 rounds. The difference between copies of one build exceeded the mean effect on several corpora, so these small changes are evidence for staying within budget.

The [earlier M5 run](sweep/m5/report.md) from the handoff separately passed at 1.0091 worst, with a [geomean ratio](data/m5.cold.tsv) of 0.9988. Its [manifest](sweep/m5/manifest) and [raw samples](sweep/m5/raw) compare `7b7c81d0a` with `7813a33e6`, before the shared-pointer and stack-argument changes.

## Correctness

The [first gate run](checks/default.log) passed through object checking, including 1,837 objects at each of -O0 and -O2. In five generated functions a member already held the bytes being copied back to it. Moving a copy by eight bytes went undetected because the destination's contents stayed the same. The revised fixture makes the callee change a byte and observes it after the copy. [The remaining gates](checks/remaining.log) then passed, including ASan, UBSan, LSan and 2,700 generated signatures with no unexpected differences. The earlier RAD gate passed all eight official tests.

The exhaustive run uncovered a separate test issue in the same fault injector. The checker accepted the removal of eight spills of call results that no live instruction read. Seven also reproduced with the original base's generated cases. The new test checks live IR operands and home writes before allowing this. Of 328,027 attempted spill deletions, 196,399 were rejected before and after the fix. See [the first fault counts](checks/every.log), [the final exhaustive run](checks/every-final.log) and [the final optimizer gate](checks/final-opt.log). The first run's remaining native tests were stopped after the replacement run started. The final gate compared 41,854 generated functions with the IR over 3,186,154 inputs.

The [MSan and equivalence checks](checks/msan.log) and [TSan, Csmith, number and generated cases](checks/more.log) passed. Csmith compared 133 programs at each optimization level from -O0 to -O3, with 26 timeouts and one slow unoptimized Clang program excluded.

The [1,400-seed YARPGen command](checks/head.yarpgen) exited nonzero. It compared 1,108 seeds per level, with 1,085 correct results, 23 listed refusals, zero wrong answers and zero malformed objects. Clang produced no program for 277 seeds. Fifteen timed out, including the three listed refusals at seeds 86, 108 and 409. [409](checks/head.409.yarpgen) reproduced its four listed refusals alone. [86](checks/head.86.yarpgen) and [108](checks/head.108.yarpgen) still timed out alone on the build host. Their Clang binaries reserve 5.78 and 7.17 GB of BSS. [Direct compilation](checks/yp-limits) at every level reproduced the 2 GiB limit for both seeds. The [unmodified harness on CPU 2](checks/ypcheck.log) completed seeds 86 through 108 with the installed Clang 23.1.1. At each level 13 matched, both listed refusals appeared, and there were no new failures or timeouts. Eight seeds produced no program. The timeout and no-program cases in the full run are excluded from its match count.
