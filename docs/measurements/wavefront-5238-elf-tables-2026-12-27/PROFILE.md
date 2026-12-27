# Where Wavefront spends ELF_WRITE on the Ryzen 7 9700X

Baseline for [buster#5238](https://github.com/buster14a/buster/issues/5238), taken on
[44984253b78fc8c52df1d770e010955903999858](https://github.com/buster14a/buster/tree/44984253b78fc8c52df1d770e010955903999858)
after local PC-relative folding, the slab writev changes, and omission of unreferenced undefined symbols.
All results here precede the choice of implementation.

## Cold process budget

Fresh `buster-cc -c` processes on CPU 2, one existing tmpfs output file per unit, average of 11 `perf stat` runs.
Counts per token use the token counts of the trace driver on the same inputs.
The branch column multiplies user mispredicts by 25.6–35 cycles as a sensitivity estimate.
Those cycles overlap work already in the user column. Only user + kernel adds to total.

| Input | Tokens | Insns/token | IPC | Missed branches/token | Branch estimate | User cycles/token | Kernel cycles/token | Total |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| raddbg | 2,935,264 | 172.41 | 3.07 | 0.43876 | 11.23–15.36 | 56.13 | 7.59 | 63.72 |
| radbin | 613,629 | 214.20 | 2.85 | 0.72527 | 18.57–25.38 | 75.11 | 11.18 | 86.29 |
| lnk | 766,006 | 212.07 | 2.67 | 0.83948 | 21.49–29.38 | 79.39 | 10.64 | 90.03 |
| sqlite3 | 671,742 | 157.65 | 2.32 | 0.94193 | 24.11–32.97 | 68.07 | 4.36 | 72.43 |

### Stage on the unmodified trace driver

`buster-wf --perf-stages 17` reuses a warmed compiler with contiguous output. These are averages.
BE_STAL counts stalled dispatch slots. The L1D event is the same one as in the issue.
See [stock](stock/) for each full report, the cold stat counts, and the actual section sizes.

| Input | ELF_WRITE kcycles | kinsns | IPC | L1D misses (k) | BE_STAL (M) | All stages (M cycles) |
|---|---:|---:|---:|---:|---:|---:|
| raddbg | 1,792 | 2,700 | 1.51 | 196.78 | 8.652 | 158.994 |
| radbin | 176 | 413 | 2.35 | 21.50 | 0.490 | 46.923 |
| lnk | 282 | 688 | 2.44 | 35.89 | 0.765 | 59.683 |
| sqlite3 | 349 | 861 | 2.47 | 37.49 | 0.919 | 45.888 |

The entire warm raddbg stage is 1.13% of all stages. It retires 0.92 instructions/token and misses
0.00316 branches/token (0.081–0.111 cycles/token at the same penalty) in 0.611 cycles/token.
It reports 15k op-cache misses and 0.32k L1I misses. The generic L1I event on Zen 5 is undocumented.
The 32 KiB L1I and op-cache are shared with much hotter compiler code. Changes to layout can easily hide
a gain this small, so a change needs the whole-compiler placement sweep in addition to the stage counters.

### Who calls memmove

The 9700X PMU refused `cycles:u --call-graph lbr` on every input (see `*.lbr`). Used DWARF with
512-byte stack dumps and a period of 121,007 user cycles instead. No samples were lost. `memcpy`
calls here resolve to `memmove`. Each cell below is the number of cycle samples at that site,
not a call count. `*.pcs` gives every caller and return PC minus one, plus the PCs inside `wf_build_elf`.
The loops for symbol/string and for text/data relocations are disjoint in the linked driver.
[scripts/sites.c](scripts/sites.c) groups the PCs for this exact binary. Check the addresses with
`objdump -d -Mintel --disassemble=wf_build_elf base-bin/buster-cc`.

| Input | Compiles | All memmove | .rodata | .data | .strtab | Other callers | Name prefetch | Lookup and copy setup | Symbol and remap | .rela.text | .rela.data |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| raddbg | 90 | 1,303 | 40 | 377 | 218 | 668 | 47 | 32 | 50 | 172 | 28 |
| radbin | 160 | 304 | 4 | 1 | 12 | 287 | 7 | 10 | 13 | 29 | 10 |
| lnk | 140 | 324 | 8 | 5 | 30 | 281 | 15 | 21 | 41 | 32 | 6 |
| sqlite3 | 160 | 306 | 4 | 5 | 48 | 249 | 13 | 26 | 30 | 62 | 8 |

The three section/name columns are the copy callee, the last five columns its caller's own PCs.
Sample skid and the small counts limit any split of the fused symbol loop. In that loop on raddbg,
218 of 347 samples are in the copy itself. The leading non-ELF callers are `wf_compile_memory`
(146), `wf_lazy_prepare_tile_slice_cold` (113), and `wf_grow_lazy_toks_cold` (97). On radbin they are
`wf_compile_memory` (54), `wf_lazy_prepare_tile_slice_cold` (51), and `wf_pp_expand_stream_local` (32).
There are no .text or .tdata copy samples. The encoder already puts .text at its final offset.
Mapped outputs still copy .rodata and .data into the file mapping. Large slab sections use the writev
path of [#5804](https://github.com/buster14a/buster/pull/5804).

## The 60% condition

A separate instrumented build reads four hardware counters per boundary. No counters in the loops.
Each cold compile has its own process. Both a reused tmpfs file (MAP_SHARED) and a btrfs file
(section slabs) were checked against an unmodified compiler with `cmp` before collecting 41 repetitions.
The probe verifies the name and relocation counts across repetitions. The stage in each repetition is
the sum of the user cycles in the build and file phases. The empty calibration interval and diagnostic
census after assembly are excluded. [shares.tsv](shares.tsv) gives quartiles of the per-compile shares.

The narrow column counts only final relocation packing and the fused .symtab/.strtab/remap loop.
The next column includes deciding which local PC-relative relocations to emit, patching the ones resolved in
this unit and compacting the survivors (`fold`). The writer starts with 64,320 raddbg text relocations
and ends with 34,966 after compaction and appending TLS relocations. **Both folding and packing have to be in scope** to reach 60%.
This excludes null tests, GOT and TLS handling, finding unreferenced symbols, unwind records, bulk copies
and the file handoff from the numerator. The trace column uses the analogous sum of 21-repetition averages.

| Input | Mapped narrow | Mapped with fold (Q1 / median / Q3) | Slab narrow | Slab with fold | Warm trace with fold |
|---|---:|---:|---:|---:|---:|
| raddbg | 35.62% | 60.39 / 60.71 / 60.92% | 48.74% | 82.38% | 61.52% |
| radbin | 33.26% | 72.92 / 73.47 / 73.82% | 34.93% | 77.49% | 77.27% |
| lnk | 37.55% | 74.80 / 75.13 / 75.62% | 40.73% | 78.39% | 78.75% |
| sqlite3 | 39.39% | 77.73 / 78.04 / 78.19% | 40.72% | 79.58% | 80.45% |

### Cold mapped output, medians

Each cell gives **thousands of user cycles / thousands of L1D misses**. Column medians need not sum.
[profile/](profile/) has raw rows and full medians, including every other phase on both paths.
The diagnostic warm stage sums to 1.814M cycles for raddbg vs 1.792M stock.

| Input | Fold | Symbols + names | .rela.text | .rela.data | Sections | File | Total |
|---|---:|---:|---:|---:|---:|---:|---:|
| raddbg | 515.4 / 58.8 | 471.1 / 10.5 | 223.9 / 22.4 | 41.4 / 5.5 | 535.0 / 65.6 | 0.4 / 0.0 | 2066.0 / 197.6 |
| radbin | 75.4 / 9.9 | 36.7 / 2.9 | 20.8 / 1.9 | 5.3 / 0.4 | 8.4 / 1.8 | 0.3 / 0.0 | 188.9 / 22.0 |
| lnk | 122.2 / 16.2 | 89.0 / 6.3 | 29.4 / 1.9 | 4.7 / 0.4 | 9.2 / 1.9 | 0.3 / 0.0 | 325.8 / 36.9 |
| sqlite3 | 131.4 / 16.7 | 81.6 / 4.1 | 43.5 / 2.7 | 8.7 / 0.8 | 8.0 / 2.3 | 0.3 / 0.0 | 340.6 / 37.5 |

The cold raddbg name and symbol loop has **3.265M BE_STAL** in just 10.5k misses. Folding has
2.088M and the two final Rela streams together have 0.549M. Bulk section copies cost 4.095M.
On slabs those section copies go away, yet symbols still take 470k cycles and 3.25M BE_STAL.
File time has a large kernel component. The raddbg btrfs writev phase takes 1,437 µs of counter
enabled time with just 5.5k user cycles. On tmpfs the file phase takes 0.69 µs since the data
already went to the mapping. These figures do not price durability.

### Actual table sizes and name sources

The first rows of `profile/*.tsv` count source-backed and pool-backed identifier slices separately.
Raw pool offsets need strlen. Omitted symbols have no ELF entry and get remap index zero.
Text and data columns give the number of direct section references / all final records.
The units have no separate .rela.rodata or .rela.tdata stream.

| Input | Symbols before omission | Omitted | Source ID | Pool ID | Raw pool | 1–8 / 9–16 / 17–32 / 33–64 / 65+ bytes | Text | Data |
|---|---:|---:|---:|---:|---:|---|---:|---:|
| raddbg | 3912 | 19 | 2768 | 1125 | 0 | 535 / 1173 / 1899 / 286 / 0 | 6203 / 34966 | 8338 / 8706 |
| radbin | 1108 | 16 | 849 | 243 | 0 | 341 / 312 / 358 / 81 / 0 | 1678 / 2893 | 566 / 635 |
| lnk | 2062 | 19 | 1400 | 643 | 0 | 203 / 537 / 1107 / 196 / 0 | 1666 / 2890 | 545 / 612 |
| sqlite3 | 2823 | 19 | 2792 | 3 | 9 | 186 / 1032 / 1566 / 20 / 0 | 1138 / 3981 | 669 / 1129 |

The raddbg remap has 15,652 bytes. The two Rela streams alone write 1,048,128 bytes, 16,377
cache lines' worth. Their inputs are 16-byte records. The symbol records occupy 93,552 bytes and
the names 75,933 bytes. The set of identifier offsets and lengths is much larger and more sparsely
read. The `src bytes` field in the cold count logs is the low arena high-water mark, which excludes
headers mapped at the other end. The IBS build uses the entire source allocation for address matching.

## Memory samples

[AMD IBS op](ibs/), period 350,000, on cold writes to tmpfs. The table shows the corresponding
phase only. Excludes coincidences at the same address during other parts of the compile.
No lost or throttled samples were reported. The small numbers are a limit, especially on radbin.

| Input | Compiles | Name loads with weight >80 / all | ID offset + length L1 / all | Symbol L1 / all | Rela input L1 / all | Remap L1 / all in packing | Rela output stores |
|---|---:|---:|---:|---:|---:|---:|---:|
| raddbg | 560 | 9/17 | 22/27 | 46/46 | 289/296 | 52/52 | 211 |
| radbin | 1000 | 1/1 | 10/12 | 32/32 | 38/39 | 2/2 | 20 |
| lnk | 1000 | 1/6 | 12/12 | 53/53 | 32/33 | 1/3 | 27 |
| sqlite3 | 1000 | 6/13 | 23/24 | 66/66 | 55/65 | 11/12 | 43 |

On raddbg 8 of 16 source reads and the one pool read have weight over 80. The records and remap
show very little long-latency load traffic. Output first touches are stores. IBS gives their addresses
but does not tell how many of the 27.9k L1D misses during packing were write allocations. The streaming
input and output of the two Rela loops together cover about 27.3k cache lines. In folding, all 25 sampled
relocation loads hit L1 and 84 of 88 remap loads hit L1, while 52 stores patched .text. The warm trace
also puts 3.98k branch misses in folding, 3.31k in text serialization and 1.73k in symbol emission.

These counts motivate three experiments. Measure the cost of the short, variable-trip patch loop in
folding, test batched remapping and sequential 24-byte record output, and vary name lookahead and
bounded name copies. A remap prefetch would need evidence of a benefit despite the high L1 hit rate.
Check changes on the real writer, including behavior on smaller units. No section copy or syscall
changes are indicated by this breakdown.
