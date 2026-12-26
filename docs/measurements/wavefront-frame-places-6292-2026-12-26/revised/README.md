# Frame addresses with a shared computed goto

[Issue #6292](https://github.com/buster14a/buster/issues/6292) • [PR #6531](https://github.com/buster14a/buster/pull/6531) • [Reproduction](REPRODUCE.md) • AMD Ryzen 7 9700X, CPU 2

I compared [`05bdbfe16` with `a96b69af5`](https://github.com/buster14a/buster/compare/05bdbfe16309204145b2e7e1260610dcf29bdbab...a96b69af53d510c37d8d48227c1811cbbaf99520) after bringing the branch up to date with #6527. The earlier [measurements](../README.md) remain available, including the failing Lua runs. The new selector keeps the two LEAs for a member value only in functions where several predecessors enter a live computed goto with several targets. Small copies and fills still use their frame operands. There is no padding change.

All 64 cold compile cells passed. Across six programs the speedup was 1.0099×. The original `calls` loss is gone at fixed addresses and across 64 more layouts. `tables` exceeded 1.02 in one standard placement on the original pair. Two independent fresh-copy groups there gave 1.0067 and 1.0127. [The file comparisons](#does-the-tables-result-follow-the-code) include every measured pair.

## Why restrict this case

In the original comparison, short member LEAs changed the body of `luaV_execute` even with the entry address held at `0x412020`. I found 23 pairs of LEAs on the frame object at `rbp-0x6e8`. The [first two](checks/members) each computed `rdx = rbp-0x6e8+0x3d8`. One frame LEA for `rbp-0x310` instead of two instructions saves seven bytes in each case.

| Site | Main | Unrestricted fold | Shared dispatch |
| --- | ---: | ---: | ---: |
| First member | 0x412c5e | 0x412c5e | 0x412c5e |
| Second member | 0x412cbc | 0x412cb5 | 0x412cbc |
| First call to `luaD_poscall` | 0x412e92 | 0x412e84 | 0x412e92 |
| Call to `luaD_precall` | 0x41321e | 0x413210 | 0x41321e |
| Bytes in `luaV_execute` | 26,481 | 26,329 | 26,481 |

The dispatch table has 78 indexed loads. The handlers converge on a single `jmp rcx` at `0x41252b`. This jump itself stayed put. Its targets and the branches returning to it moved. The `calls` workload is recursive Fibonacci. Retired instructions were almost unchanged with the unrestricted fold, even as the fixed-address comparison took 9.15% longer. The disassembly and timings identify a cost of changing this layout. They do not identify a unique branch or microarchitectural cause.

The [object bytes](data/dispatch.tsv) of `luaD_precall`, `luaD_poscall`, `luaD_pretailcall`, `luaD_call` and `luaF_close` agree for all three builds. Some linked addresses still differ. The new `luaV_execute` and main [match instruction for instruction](checks/normalized.sha) with numeric direct-call and RIP-relative target addresses normalized. All internal branch addresses remain in that comparison.

### Two checks on the mechanism

I tried folding a scaled index on a local array into an ordinary frame load or store. The dispatch sequence lost a LEA and `calls` retired 1.62% fewer instructions. At `0x412020` it cost only 0.18% more time, but the cost at `0x412030` was 7.62%. I left this experiment out of the PR. [Samples](data/trial.tsv) and [medians](data/trial-matched.tsv).

Next I withheld member folding in functions with computed gotos. The final change narrows that restriction to shared dispatch. [All eight Lua executables](checks/driver-match) used in this experiment match the final ones byte for byte. These are 25 interleaved pairs per workload per layout on [the integrated base](data/trial2.tsv). Ratios divide the median elapsed time on the candidate by that on main. [Original layouts](data/trial2-original.tsv) and [fixed addresses](data/trial2-matched.tsv).

| Script | Layout 1 | 0x412000 | 0x412010 | 0x412020 | 0x412030 | Fixed address geomean |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| calls | 0.9924 | 0.9972 | 1.0032 | 0.9694 | 0.9968 | 0.9915 |
| closures | 0.9977 | 0.9963 | 0.9866 | 1.0008 | 1.0113 | 0.9987 |
| tables | 1.0055 | 0.9924 | 1.0046 | 1.0023 | 1.0029 | 1.0005 |

The largest fixed-address increase here was 1.13%. The two time medians for `calls` at `0x412020` were 22.149 ms and 21.471 ms. The base ran somewhat slower at this address than in the other trials. I would draw no speedup conclusion for Lua from that point alone.

## Runtime guard on the integrated pair

Each entry is the [ratio of the two median times](data/guard2.tsv) in 25 interleaved pairs. A value above 1 is slower on the candidate. The original measurements by layout are [0](data/s-guard-0.tsv), [3](data/s-guard-3.tsv) and [6](data/s-guard-6.tsv).

| Program | 0 | 3 | 6 | Limit |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 0.9961 | 0.9874 | 0.9973 | 1.01 |
| radbin | 0.9506 | 0.9576 | 0.9715 | 1.01 |
| arithmetic | 0.9890 | 1.0136 | 1.0033 | 1.02 |
| calls | 0.9920 | 1.0076 | 1.0009 | 1.02 |
| closures | 0.9928 | 1.0104 | 0.9863 | 1.02 |
| strings | 0.9822 | 0.9994 | 0.9906 | 1.02 |
| tables | 0.9883 | 1.0074 | **1.0297** | 1.02 |

### Does the tables result follow the code?

The first layout-6 `tables` result exceeded the limit. The earlier 25 pairs using the same baseline executable and an identical copy of the candidate gave 1.0113. I repeated all three placements with **both original pairs of files interleaved with four fresh copies per build**. Each file ran 25 times in each placement. The files are separate copies made with reflinks disabled. Every copy was checked with `cmp` and SHA-256. There were no excluded samples.

In the same layout-6 run, main2/shared gave 1.0266 again while base/dispatch gave 0.9896. The code for each arm is byte-identical across its files. The four fresh copy ratios were 0.9950, 1.0053, 1.0061 and 1.0202. Even the baselines alone ranged from 53.012 to 54.195 ms. The candidate medians ranged from 52.982 to 54.556 ms. This is substantial file-to-file variation even at identical virtual addresses. I did not establish its hardware cause.

The fresh comparison uses the mean of the per-file medians for each arm and divides candidate by base. I ran a second set of eight fresh copies per arm because one of the first four still narrowly exceeded 1.02. The second sample reverses the order within alternate file pairs. The table keeps both experiments and the first result separate.

| Layout | Original | Four fresh copies | Eight more | All 12 | Individual fresh-pair range |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0 | 0.9883 | 0.9947 | 0.9862 | 0.9890 | 0.9782–1.0079 |
| 3 | 1.0074 | 1.0036 | 0.9849 | 0.9911 | 0.9360–1.0095 |
| 6 | **1.0297** | 1.0067 | 1.0127 | 1.0107 | 0.9892–1.0370 |

At layout 6 the 12 fresh file medians averaged 53.745 ms and 54.318 ms. Pooling all 300 samples per arm instead gives medians of 53.853 ms and 54.361 ms, a ratio of 1.0094. Four of the twelve individual pairs exceeded 1.02. Both independent fresh-copy averages are within the limit. The comparison supports a cost around 1% in this layout and substantial variation between copies. It cannot guarantee that every pair of files will be within 2%.

* [Four copies and the originals](data/tables2.tsv), [file medians](data/tables2.summary.tsv), [hashes](checks/tables2-hashes), [run log](checks/tables2.log)
* [Eight fresh copies](data/tables3.tsv), [file medians](data/tables3.summary.tsv), [hashes](checks/tables3-hashes), [run log](checks/tables3.log)

## Wider Lua placements

I repeated the original [failing layout](data/s-extra-1.tsv) with 16 interleaved pairs and the [first](data/s-extra-8.tsv) and [second](data/s-extra-40.tsv) groups of 32 other layouts with four pairs per layout. [Summaries](data/extra2.tsv) and [per-layout medians](data/extra2.layouts.tsv) include cycles, instructions, branches and misses.

| Script | Layout 1 | Geomean of 8–71 | Range on 8–71 |
| --- | ---: | ---: | ---: |
| calls | 0.9958 | 0.9955 | 0.9004–1.1184 |
| closures | 1.0007 | 1.0070 | 0.9652–1.1079 |
| strings | 1.0120 | 0.9957 | 0.9496–1.0343 |
| tables | 0.9937 | 1.0001 | 0.9313–1.0348 |
| arithmetic | 0.9958 | 0.9997 | 0.9557–1.0682 |

The original 1.0280 geomean for `calls` did not recur. Individual layouts still vary. In layout 59, for example, main put `luaV_execute` at `0x4260a0` and the candidate put it at `0x426000`. The time went from 21.413 to 23.948 ms. Placing the same function at different offsets in a cache line can still move a run between the two timing groups.

The comparison below groups the samples by [actual addresses](data/addresses2), using the original cutoff of 22.8 ms for the faster group. [All counts](data/positions2.tsv) are for layouts 8–71.

| Entry mod 64 | Main ms | Candidate ms | Main under 22.8 ms | Candidate under 22.8 ms |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 23.777 | 23.685 | 0 of 16 | 0 of 17 |
| 16 | 23.584 | 23.573 | 0 of 18 | 0 of 15 |
| 32 | 21.585 | 21.603 | 16 of 16 | 22 of 22 |
| 48 | 21.905 | 21.897 | 14 of 14 | 10 of 10 |

The unrestricted build had **0 of 22** faster runs at offset 32 against 16 of 16 on main. The restriction restores the faster group for that offset, consistent with the separate matched-address comparison.

## Six programs in eight layouts

The six-program speedup is **1.0099×**. In this table speedup divides main time by candidate time. Each layout contributes the median of four interleaved pairs. Lua is the sum of the five script medians in a layout. The rightmost column counts layouts with a lower candidate time.

| Program | Main ms | Candidate ms | Speedup | Faster layouts |
| --- | ---: | ---: | ---: | ---: |
| speedtest1 | 273.673 | 272.119 | 1.0057× | 6 |
| bzip2 | 67.556 | 67.578 | 0.9997× | 3 |
| zlib | 99.635 | 99.592 | 1.0004× | 4 |
| radbin | 148.910 | 143.566 | 1.0372× | 8 |
| radlink | 474.288 | 466.442 | 1.0168× | 7 |
| Lua | 228.645 | 228.647 | 1.0000× | 3 |

`radbin` retired 2.18% fewer instructions with 3.27% more branch misses. `radlink` retired 1.24% fewer instructions. bzip2 took 0.03% more time. The geometric mean of the six speedups was above 1 in all eight layouts. See [even](data/whole-second-0246.tsv) and [odd](data/whole-second-1357.tsv) samples, [layout medians](data/second.layouts.tsv), [programs](data/second.programs.tsv) and [ratios](data/second.relative.tsv).

## Cold compile sweep

All 64 placements passed the 1% gate on the first pass. The [official report](sweep/sweep-2/report.md) uses the combined medians across the separately named copies, including the control labels. The geomean of the eight mean head/base ratios was **0.9977**. The slowest ratio was **1.0071** on musl at p3168. The [absolute times](data/sweep-2.cold.tsv) are in milliseconds. See also [per-placement measurements](data/sweep-2.pads.tsv), [manifest](sweep/sweep-2/manifest), [raw samples](sweep/sweep-2/raw) and [machine](sweep/sweep-2/machine).

| Corpus | Main ms | Candidate ms | Mean ratio | Slowest | Main again / main |
| --- | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 36.086 | 36.028 | 0.9984 | 1.0005 | 1.0021 |
| shell | 10.346 | 10.332 | 0.9986 | 1.0004 | 1.0005 |
| lua33 | 18.329 | 18.336 | 1.0004 | 1.0038 | 0.9996 |
| musl1336 | 68.780 | 68.977 | 1.0029 | 1.0071 | 0.9990 |
| ctest220 | 6.079 | 6.074 | 0.9991 | 1.0045 | 0.9970 |
| raddbg | 105.941 | 105.361 | 0.9945 | 0.9964 | 0.9999 |
| radbin | 28.544 | 28.385 | 0.9944 | 0.9970 | 0.9990 |
| lnk | 48.810 | 48.498 | 0.9936 | 0.9968 | 0.9992 |

## Generated instructions and checks

The [static counts](data/static2.tsv) use the same `objdump` reader as before. Code sizes here are object `.text` in bytes. The two adjacency columns count frame LEAs immediately followed by another LEA or a move through the resulting register.

| Unit | Instructions | Frame LEAs | Then LEA | Then move | .text |
| --- | ---: | ---: | ---: | ---: | ---: |
| lnk.c | 319,154 → 299,367 | 21,067 → 6,757 | 5,018 → 50 | 7,107 → 606 | 1,375,043 → 1,325,639 |
| radbin | 138,508 → 132,545 | 6,644 → 3,269 | 2,137 → 48 | 2,045 → 280 | 627,049 → 611,961 |
| sqlite3.c | 246,326 → 245,779 | 2,314 → 2,282 | 440 → 5 | 37 → 48 | 913,733 → 911,157 |
| lvm.c | 9,244 → 9,227 | 119 → 119 | 28 → 23 | 0 → 0 | 35,126 → 35,094 |

The remaining 23 pairs in `lvm.c` are the deliberate exception described above. The [copy and fill probe](checks/probe2) agreed with Clang on all 128 inputs for each of the 67 sizes. [Base](checks/main2.run64) and [candidate](checks/shared.run64) show the 64-byte case. [Both unoptimized driver objects](checks/o0.log) have the same SHA-256 digest.

The new B2 test checks ordinary and shared computed gotos with the same member offset. It [fails before the restriction](checks/pre-shape.log) and [passes with it](checks/shape.log). The [exhaustive checker run](checks/every-shared.log) rejected all 891 eight-byte shifts of the frame operands. Across 9,551,688 seeded faults, the checker rejected 9,319,197 and the rest changed nothing. All 41,854 generated functions matched the IR on 3,186,154 inputs.

The [14 default gates](checks/default2.log), [MSan and equivalence](checks/msan2.log) and [TSan, Csmith, numbers and generation](checks/more2.log) passed. Csmith compared 133 programs at each optimization level without a difference. Of the 27 exclusions, 26 timed out and one was too slow at `-O0`.
[YARPGen on this host](checks/shared.yarpgen) compared 1,121 of 1,400 programs per level. Each level had 1,097 right, 24 expected refusals and zero wrong or malformed results. There were 277 cases with no program. Seeds 86 and 108 timed out in the reference run. Because both have listed refusals, the command exited nonzero with eight missing known results. A [single-seed run](checks/shared-ypcheck.log) reproduced #5311 for 86 but had no successful O2 control. I then ran [85–86 and 107–108](checks/shared-ypcheck3.log) on the 9700X with the same drivers and host Clang 23.1.1. All eight expected refusals occurred, and 85 and 107 matched Clang at all four levels. Both checks exited successfully.
