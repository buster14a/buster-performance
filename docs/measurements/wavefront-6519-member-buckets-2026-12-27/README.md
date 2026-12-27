# Where Folio's fresh-process gain comes from

[Wavefront #6519](https://github.com/buster14a/buster/issues/6519) · 2026-12-27 · [buster 26024aa7ff43](https://github.com/buster14a/buster/tree/26024aa7ff434c8013c06b9e750b89f694c0c2c9) · 0C, one Ryzen 7 9700X thread

**Keep direct indexing on the current layout.** First-use indexing alone cost 1.90 ms on the eight-project sum. Compact initial storage alone saved 15.33 ms. Adding first-use indexing *there* saved a further 3.19 ms. The combined speedup was **1.0410×** with existing destinations and **1.0403×** with new destinations. [Folio](../wavefront-4961-strict-10x-2026-12-26/) had reported 1.0442× on an earlier pin.

The directory benefit is conditional. It repeated on compact storage for both destination policies, primarily on musl. The combined build lost on Lua, and the dense-header control slowed by 1.5%. There is no compiler change in this record. The useful follow-up is to qualify compact storage with the direct control still present, including a way to handle dense headers. A directory-only change on the existing layout has no case here.

## Hardware budget

Cold musl, measured on this pin at placement 0. [Work](raw/tokens-out.tsv) is 5,015,271 preprocessed tokens consumed by lowering across 1,336 independent processes. [Counts](counters.tsv) and [per-token values](musl.tsv) cover the entire invocation loop on CPU 2. Kernel work includes process creation, memory management, I/O and exit. It cannot all be charged to the member table.

| Per token except IPC | Ordinary direct | Ordinary first-use | Compact direct | Compact first-use |
|---|---:|---:|---:|---:|
| User instructions | 355.40 | 355.43 | 355.39 | 355.41 |
| User cycles | 148.41 | 147.44 | 141.69 | 140.82 |
| User IPC | 2.395 | 2.418 | 2.508 | 2.524 |
| Mispredicted branches | 1.149 | 1.148 | 1.102 | 1.102 |
| L1I miss events | 22.59 | 23.51 | 21.82 | 21.84 |
| Op-cache miss events | 23.91 | 24.06 | 23.63 | 23.50 |
| L2 data accesses / hits | 4.05 / 3.23 | 4.05 / 3.22 | 3.95 / 3.11 | 3.91 / 3.07 |
| L1 data TLB misses | 0.313 | 0.316 | 0.213 | 0.209 |
| Kernel cycles | 227.39 | 228.48 | 217.49 | 215.32 |
| Total cycles | 376.68 | 376.74 | 360.03 | 357.12 |

At eight dispatched operations per cycle, 331.83 retired user operations per token give an optimistic 41.48-cycle floor for unchanged work. At 25.6–35 cycles per miss, 1.149 branch misses expose 29.4–40.2 cycles if serialized. These bounds overlap. The 32 KiB L1I and op-cache still see substantial traffic. Counts from different PMU groups are separate medians. Their differences are estimates.

The hypothesis was that writing fewer scattered pages would cut kernel work in short processes. Kernel cycles on musl rose by 5.46 M with the ordinary directory. Moving storage first saved 49.67 M, then enabling the directory there saved 10.86 M more. Taken together that is 60.53 M fewer, against 69.2 M reported previously. User instruction counts varied by less than 0.02% across the four builds.

## Timings

`od` and `of` use ordinary storage. `cd` and `cf` use compact storage. The second letter means direct or first-use. Values are elapsed milliseconds. Ratios divide the earlier column's time by the later one's, so a value above 1 is faster. Every source in this table gets a fresh compiler process and emits its own object. Destinations already exist.

| Project | od | of | cd | cf | od/of | cd/cf | od/cf |
|---|---:|---:|---:|---:|---:|---:|---:|
| sqlite3 | 8.902 | 8.922 | 8.987 | 8.917 | 0.9978 | 1.0079 | 0.9983 |
| shell | 3.365 | 3.369 | 3.379 | 3.370 | 0.9989 | 1.0025 | 0.9986 |
| lua33 | 27.115 | 27.187 | 27.470 | 27.207 | 0.9974 | 1.0097 | 0.9966 |
| musl1336 | 339.807 | 341.513 | 325.804 | 322.840 | 0.9950 | 1.0092 | 1.0526 |
| ctest220 | 34.392 | 34.389 | 32.608 | 32.655 | 1.0001 | 0.9986 | 1.0532 |
| raddbg | 34.689 | 34.799 | 34.686 | 34.737 | 0.9969 | 0.9985 | 0.9986 |
| radbin | 9.760 | 9.769 | 9.758 | 9.784 | 0.9990 | 0.9973 | 0.9975 |
| lnk | 12.568 | 12.546 | 12.575 | 12.566 | 1.0018 | 1.0007 | 1.0002 |
| Three lists | 401.314 | 403.090 | 385.883 | 382.701 | 0.9956 | 1.0083 | 1.0486 |
| **All eight** | **470.599** | **472.494** | **455.268** | **452.075** | **0.9960** | **1.0071** | **1.0410** |

About 83% of the 18.52 ms saving comes from taking the compact step first. This decomposition depends on order. The directory's effect changes by 5.09 ms between layouts. The three-list result was 1.0486× compared with the earlier 404.544 → 384.484 ms. This time Lua lost 0.34% overall at all four placements. The compact directory itself helped Lua and musl at all four and was mixed on c-testsuite.

| Control | od | of | cd | cf | od/of | cd/cf | od/cf |
|---|---:|---:|---:|---:|---:|---:|---:|
| New destinations, all eight | 481.955 | 482.945 | 466.620 | 463.299 | 0.9980 | 1.0072 | 1.0403 |
| Native batch, three lists | 35.336 | 35.334 | 35.402 | 35.379 | 1.0001 | 1.0007 | 0.9988 |
| Independent batch, three lists | 122.431 | 122.505 | 122.691 | 122.529 | 0.9994 | 1.0013 | 0.9992 |
| Dense include, new destination | 5.684 | 5.703 | 5.752 | 5.770 | 0.9966 | 0.9969 | 0.9851 |

The normal large inputs stay direct. The combined build lost 0.14% on raddbg and 0.25% on radbin, and gained 0.02% on lnk. With new files it lost 0.34% on raddbg and 0.50% on radbin. Even a direct path can move when new code is compiled. SQLite's compact-direct copy control differed by up to 3.21%. Avoid attributing each sub-percent movement to the directory.

The [dense input](data/dense.log) is a 45-byte file including the pin's `memb_sat.c`. The local untimed include check selected medium storage. It encountered 42,000 fields, exhausted all 8,192 sets, made 60,783 insertion probes and used the overflow fallback. Compact-direct incurred 2,146 faults against 1,949 on ordinary-direct. First-use incurred essentially the same fault count on compact. All 6,708 indexed read probes in the separate include check became dependent. Its 0.31% loss against compact-direct held at every placement. The direct guard for known dense units cannot predict expansion from top-level bytes alone.

## Variation

The columns below give paired speedups, wins out of four placements and the central 95% of the placement resamples. See [all projects and controls](timing.tsv) and [individual placements](pads.tsv).

| Comparison, all eight | Existing files | New files |
|---|---|---|
| Directory on ordinary | 0.9960, 0/4, [0.9921, 0.9989] | 0.9980, 1/4, [0.9962, 0.9995] |
| Compact with direct indexing | 1.0337, 4/4, [1.0329, 1.0345] | 1.0329, 4/4, [1.0316, 1.0341] |
| Directory on compact | 1.0071, 4/4, [1.0056, 1.0082] | 1.0072, 4/4, [1.0061, 1.0083] |
| Combined | 1.0410, 4/4, [1.0401, 1.0419] | 1.0403, 4/4, [1.0392, 1.0414] |

The largest aggregate copy discrepancy on the existing-file run was 1.83% for `of`. This exceeds the ordinary loss. Its four placement ratios ranged from 0.9903 to 0.9998. The new-file control had at most 0.18% copy discrepancy for that comparison. For `cd/cf` the maxima were 0.37% and 0.27%. The first executions of the copies also gave 1.0075× and 1.0071× on compact. Treat the ordinary result as lack of a repeatable advantage. The exact size of the loss is less certain. Four placements on one host do not establish a population interval.

## Where the pages and loads went

Fresh musl totals except for the KiB columns, which are means per process. [Memory and probe census](memory.tsv) is from separate, untimed executables. [Faults](timing.tsv) are the timed children's `wait4` sum of minor **plus** major faults, averaged over repeated runs. This timer cannot split them.

| Build | Store KiB, init → end | Directory KiB, init → end | Anonymous KiB, init → end | Faults | Kernel M cycles |
|---|---:|---:|---:|---:|---:|
| od | 509.32 → 509.32 | 0 → 0 | 2261.52 → 2791.65 | 251,269 | 1,140.43 |
| of | 509.32 → 509.32 | 0 → 2.35 | 2261.50 → 2790.99 | 253,166 | 1,145.89 |
| cd | 0.38 → 15.92 | 0 → 0 | 2213.90 → 2686.22 | 213,426 | 1,090.76 |
| cf | 0.38 → 1.15 | 19.79 → 19.79 | 2213.93 → 2669.91 | 203,561 | 1,079.90 |

- With ordinary storage almost the full 512 KiB member range was already resident at initialization. Reordering it saved no resident store pages. The separate directory had to be touched. Faults rose by 1,896.
- With compact storage the directory overlapped pages already resident in the image. Assigning sets consecutively reduced resident store pages from 21,778,432 to 1,568,768 bytes summed across musl. End-of-compile anonymous memory fell by 22,315,008 bytes. Faults fell by 9,865 on this step and by 47,708 overall.
- The [observer](count.h) uses `mincore` on each page intersecting a range. A 16 KiB directory can intersect five 4 KiB pages. Resident pages include shared backing and any huge-page coverage. The process-level `Anonymous` field of `/proc/self/smaps_rollup` measures physically backed anonymous bytes at each observation, including the observer. It is separate from reserved virtual capacity, Linux commit accounting and peak RSS. The columns overlap. Page faults also include file mappings, reads, zero-page mappings and later writes, so multiplying fault deltas by 4 KiB does not yield allocated bytes.
- Musl performed 8,334 member queries, 382 first-level misses, **three** indexed read probes and 5,386 insertion probes. Both directory builds enabled it on 1,329 of 1,336 units and assigned 5,293 sets. Three index reads depended on a directory entry, or 0.000360 per query. Insertion read the directory 5,294 times. Lua had two dependent probes in 9,011 queries. C-testsuite assigned zero sets and performed zero indexed read probes. Its gain is a control for the storage effect.
- [Pad-zero disassembly](data/lookup.log) shows `movzwl` of a 16-bit slot followed by a zero test, decrement, shift by six and the dependent `vmovdqa` of the key vector. Direct lookup shifts the logical index. The census counts source-level address dependencies, excluding pointer tests, subsequent field loads and prefetches. It is not a hardware load-retirement estimate.

## What changed in each build

The [ordinary direct driver](pin) is stock. The other three patches apply independently to the same pin. They adapt [Folio](../wavefront-4961-strict-10x-2026-12-26/patches/folio.diff). All four engines are 572,288 bytes, each set is 64 bytes, and the CLI root keeps low page offset `0xe00`.

- [Compact direct](cd.diff) puts the CLI root and initial hot arrays in a process-private, 2 MiB aligned BSS image. The driver requests huge pages for medium units and suppresses them for other image uses. Small inputs use medium initial reservations and existing growth paths. For folded storage the member backing and label offsets move to the ordinary slab. The compact factor bundles these storage choices. Its direct control reserves the identical 16 KiB gap to hold subsequent table offsets fixed.
- [Ordinary first-use](of.diff) adds the directory after existing persistent slab allocations. [Compact first-use](cf.diff) uses the reserved gap. Only eligible single small or medium inputs map sets. Known dense tiles, large and unity units, and batches keep direct indexing. This is a more conservative eligibility rule than the earlier experiment.
- All builds retain 8,192 logical sets, four lanes, the same member hash and equality, 128-probe limit and field-list fallback. A zero directory entry means empty. A missing read cannot allocate. The first insertion claims the next physical set using a one-based 16-bit entry. Dirty and undo records use physical locations. A reset clears contents while preserving assignments. The mapped path omits direct-address prefetches. This cost is in the treatment.
- The supplementary [strict overlay](../wavefront-4961-strict-10x-2026-12-26/patches/strict.diff) keeps one process and the regular argument list but turns off cross-unit preamble, header, token and identifier reuse, invalidates the predefined snapshot and clears phrase and attribute memos. Batch results are controls only. None of their throughput enters the fresh-process claim.

## Checks and boundaries

[All 24 invocations](validation.tsv) of the selected checks returned success. The logs under [validation](validation/) record known failures as well as successes.

- Per build, `diag` checked 67 required diagnostics and 28 valid controls, plus 288 invalid and 108 valid token fixtures. The advisory location check still had 0/6 location parity. `sema` had 15,779 correct and 7,397 known failures out of 23,176 cells with no new or changed failures. `values` covered 230 units, 1,215 refusal rows, 65 tile targets and 39 feature macros. Preamble and driver fixtures had zero failures.
- Base ABI checks ran 1,500 signatures and 23,700 caller/callee pairings against Clang, GCC, 0C and the stock optimizing driver. All four builds had 1,468 right, 32 as listed and zero unexpected cases. The negative tests in [the checker self-test](data/siblings.log) deliberately inject failures.
- [ASan, UBSan and leak checking](tests/members.log) exercised both first-use builds at small and medium sizes. [The test](members.c) checked initially empty storage, a non-allocating miss, collisions wrapping through set zero, updates, 16 forced sticky rollbacks, all 32,768 lanes, overflow, field-list resolution and 32 more sparse resets. It also checked the direct tiers.
- [Tiny includes](tests/include.log) cover saturation, lazy indexing, tag scope, open-array replay and a [shadowed tag under cache pressure](scope.c). The speculative case made 36 insertion probes versus 24 with explicit sizing and emitted identical bytes. Each arm matched ordinary-direct object bytes, diagnostics and dependencies, including a missing-member refusal with stale outputs. Runtime witnesses matched Clang and GCC.
- [#6517](https://github.com/buster14a/buster/issues/6517) **reproduces in all four builds**, including the unmodified driver. [180 runs](tests/io.tsv) compare regular files and 4 KiB fragmented FIFOs at sizes 0, 8,191, 8,192, 8,193 and 65,537 with and without forced inclusion. A valid trailing declaration disappears from FIFO objects. A later `#error` incorrectly succeeds and leaves an object and depfile. Regular inputs and Clang see the trailer. The four 0C builds agreed on status, diagnostics, objects and dependencies. No FIFO appears in the timings.
- These are experimental checks. The full repository qualification and landing sweep were not run. They remain required before any compiler landing. See [reproduction and data layout](REPRODUCE.md).
