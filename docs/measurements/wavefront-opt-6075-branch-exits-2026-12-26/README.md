# Branches consume short-circuit exits in B1

Measured on 2026-12-26 for [#6075](https://github.com/buster14a/buster/issues/6075) and [#5520](https://github.com/buster14a/buster/issues/5520). The object compiler is `buster-wf-opt -O2`. [The base](https://github.com/buster14a/buster/commit/1ddb37edc713020b4f1896cc5f138817dfd163ff) is main at branch time. [The candidate](https://github.com/buster14a/buster/commit/f61b4e865b590fbbd3dd2dcfac12bba8445adfe8) is called p1 in the files. Both builds use the release flags and the same Clang 23.1.4. The earlier parent used for initial program builds has the same compiler sources. The intervening #6474 changed the measurement tools. The official cold sweep uses the two commits above.

On six verified programs the geometric mean speedup is **1.0195×**. Retired instructions fell 7.26%, branches fell 9.92%, branch misses fell only 0.15%. Linked `.text` shrank on all six. The closest match to a compiler improvement carrying through to runtime is SQLite, where B1 produces 8,480 fewer rows, B2 emits 11,183 fewer physical operations and the program finishes 2.53% sooner. The largest runtime change is zlib at 1.0402×. The gaps to Clang and GCC remain substantial.

[Reproduction, input revisions and log formats](REPRODUCE.md) · [Raw timings](time) · [Counter attributes and sampled PCs](profile) · [Instruction counts](counts) · [Assembly](assembly) · [Compiler profiles](compiler) · [Checks](checks) · [Cold sweep](sweep)

## Whole programs

Wall times in ms. Eight layouts, four fresh executions per layout per arm and workload. Each layout varies the text start by a multiple of 528 bytes and rotates or reverses the object order. A layout estimate is a median of the four readings. Lua adds five script medians in the same layout. Each program gets equal weight, using geometric means over layouts and then over programs. Speedup divides main time by p1 time. The last column gives the change in wall time at the least favorable layout. Full results include each layout and the dispersion of paired log ratios.

| Program | main | p1 | Clang 2 | GCC 2 | Clang 3 | GCC 3 | Speedup | Faster | Worst time |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| SQLite | 293.71 | 286.28 | 214.26 | 215.78 | 216.10 | 216.54 | 1.0259× | 8/8 | -1.86% |
| Lua | 235.66 | 231.72 | 169.02 | 164.83 | 164.33 | 165.75 | 1.0170× | 8/8 | -0.07% |
| bzip2 | 68.05 | 67.88 | 61.42 | 58.27 | 61.79 | 59.63 | 1.0026× | 5/8 | +0.57% |
| zlib | 103.60 | 99.60 | 82.47 | 85.19 | 83.61 | 82.86 | 1.0402× | 8/8 | -3.09% |
| radbin | 151.04 | 150.12 | 72.52 | 84.66 | 72.49 | 75.50 | 1.0061× | 7/8 | +2.18% |
| lnk | 488.30 | 476.08 | 293.23 | 308.62 | 287.62 | 297.96 | 1.0256× | 8/8 | -0.67% |

The six-program speedup ranges from 1.0157× to 1.0253× by layout. The small effects in bzip2 and radbin are within the observed variation. On the same programs Clang and GCC at -O2 are 1.4205× and 1.3814× as fast as p1 respectively. At -O3 the ratios are 1.4252× and 1.4152×. The reference arms use `-ffp-contract=off` throughout the timed C workloads, the same source flags, system libraries and common objects. The target is x86-64-v3 for the first four, x86-64 with CX16 and `-fno-strict-aliasing` for both RAD programs in all arms. The kernel suite uses x86-64-v4. No LTO.

| Lua workload | main ms | p1 ms | Time | Worst time | Instructions |
|---|---:|---:|---:|---:|---:|
| arithmetic | 41.18 | 38.62 | -6.21% | -4.84% | -6.88% |
| calls | 21.90 | 21.96 | +0.27% | +3.72% | -0.57% |
| closures | 70.85 | 70.06 | -1.12% | +1.96% | -2.08% |
| strings | 46.71 | 46.77 | +0.12% | +3.34% | -1.45% |
| tables | 54.99 | 54.29 | -1.26% | +1.38% | -1.35% |

The calls and strings scripts are mild aggregate losses despite doing less work. The hardest placement for calls is 3.72% slower. Grouping by program keeps Lua from counting five times in the mean.

### Work and misses

Millions of user events for p1, with changes from main in parentheses. IPC is instructions per user cycle and MPKI is branch misses per thousand instructions. All readings come from the same executions as the wall times. Hardware counts can include library code. The instrumented executable-only counts below have a different scope.

| Program | Cycles M | Instructions M | Branches M | Misses M | IPC | MPKI |
|---|---:|---:|---:|---:|---:|---:|
| SQLite | 1561.66 (-2.63%) | 5039.13 (-2.80%) | 855.08 (-1.72%) | 8.51 (-1.03%) | 3.23 | 1.69 |
| Lua | 1262.94 (-1.74%) | 6232.64 (-2.73%) | 913.86 (-1.73%) | 3.24 (+0.36%) | 4.94 | 0.52 |
| bzip2 | 372.85 (-0.32%) | 810.15 (-0.82%) | 100.48 (-0.30%) | 6.93 (+0.27%) | 2.17 | 8.55 |
| zlib | 549.13 (-3.91%) | 1063.39 (-27.41%) | 148.22 (-42.98%) | 6.67 (-2.53%) | 1.94 | 6.27 |
| radbin | 800.91 (-0.78%) | 3362.46 (-1.90%) | 590.71 (-0.53%) | 2.43 (+1.77%) | 4.20 | 0.72 |
| lnk | 2325.80 (-3.05%) | 6973.07 (-4.74%) | 1121.39 (-2.18%) | 4.22 (+0.30%) | 3.00 | 0.60 |

### Linked .text in bytes

Pad zero, including common harness and startup code. [All binary hashes and placements](time/programs-p1.tsv) and [all reference counters](time/p1.programs.tsv) are included.

| Program | main | p1 | Clang 2 | GCC 2 | Clang 3 | GCC 3 | Change |
|---|---:|---:|---:|---:|---:|---:|---:|
| SQLite | 975770 | 948266 | 1033076 | 902931 | 1129828 | 1204019 | -2.82% |
| Lua | 227863 | 224380 | 192368 | 175009 | 201184 | 237527 | -1.53% |
| bzip2 | 77120 | 75680 | 87252 | 64264 | 90116 | 95009 | -1.87% |
| zlib | 76355 | 73763 | 68824 | 57976 | 71048 | 83256 | -3.39% |
| radbin | 639881 | 631145 | 439153 | 395093 | 776465 | 538021 | -1.37% |
| lnk | 1451289 | 1440601 | 990105 | 887614 | 1740249 | 1162174 | -0.74% |

### Where the cycles went

With a period of 99,013 user cycles the largest named samples on main include 3,082 in SQLite's `sqlite3VdbeExec`, 2,399 in `luaV_execute` on arithmetic, 1,064 in bzip2's `mainQSort3`, 3,927 in zlib's `longest_match`, 4,110 in radbin's `dw2_read_form_val` and 2,135 in lnk's `rdim_bake`. Counts include unresolved symbols in the raw files. Sampling skid means an individual PC alone does not establish a dependency's latency.

In `longest_match` the first byte mismatch decides 25,690,932 of 27,921,071 passes through the rejection chain. Here is the pad-zero path, with unrelated instructions omitted. [main](assembly/main.longest_match), [p1](assembly/p1.longest_match), [Clang -O2](assembly/clang2.longest_match) and [GCC -O2](assembly/gcc2.longest_match) have the complete routine. [Dynamic counts](assembly/main.zl.hot) give the executions per PC.

```asm
; main
405712: movzx  r12d,BYTE PTR [r9+r14*1]
405717: movzx  r14d,r15b
40571b: cmp    r12d,r14d
40571e: je     405728
405720: mov    r14d,0x1
405726: jmp    405742
405742: mov    r12d,0x1
405748: test   r14b,r14b
40574b: jne    40575f
40575f: mov    r14d,0x1
405765: test   r12b,r12b
405768: jne    40577e
40577e: test   r14b,r14b
405781: jne    405903

; p1
4054c2: movzx  r12d,BYTE PTR [r9+r14*1]
4054c7: movzx  r14d,r15b
4054cb: cmp    r12d,r14d
4054ce: jne    405625

; Clang -O2
406b9a: cmp    BYTE PTR [r9+r10*1],r13b
406b9e: jne    406ce0

; GCC -O2
402819: cmp    BYTE PTR [rdx+rdi*1],r10b
40281d: jne    4027f8
```

B1 already knows which operands it can skip. Each unfinished exit now holds the next such exit in its own draft target. The test that decides the answer branches to the consumer's target. A value consumer still gets a join with two predecessors. This removes intermediate Boolean values, tests, edge copies and blocks before live analysis. It leaves side effects and evaluation order intact. No later pass has to prove that a predicate can move across a statement or a write. In particular a false exit of an `if` waits for the `else` or the fallthrough destination.

On zlib this drops 8-bit tests from 124.66M to 0.42M and conditional jumps from 222.22M to 135.78M by Callgrind. User branch misses fell only 2.53%. Work removed on well-predicted paths was relatively cheap. Both Buster versions still run 137.03M zero extensions against 60.64M and 67.66M for Clang and GCC. The remaining byte comparisons above suggest operating directly on narrow operands.

On SQLite the change reduces `setcc` from 36.10M to 12.65M and 0/1 moves from 158.70M to 110.28M. There are still 595.22M loads and 198.72M stores addressed via rbp or rsp against 190.21M and 108.91M for Clang, 140.25M and 108.04M for GCC. These include locals and saved registers. They cannot be treated as spill counts. The IR dump comparison below gives static allocator counts. Lua arithmetic retains 121.29M stack loads in both Buster versions against 20.74M and 7.71M in the reference arms. `dw2_read_form_val` still copies aggregate fields via the stack. The broad memory and vectorization opportunities remain.

## Kernels and legality

The [separate kernel table](time/p1.kernels.tsv) lists all 28 array loops and 14 Track 2 entries, four placements and two rounds per arm, with digests. The array-loop binaries are byte identical for main and p1. Variation in these timings is a useful control. The apparent range from 0.9615× on `find_u8` to 1.0605× on `max_i32` cannot be attributed to an optimizer change. No kernel gain is claimed. In the fixed-work run, Clang -O2 is 60.54× as fast as main on `copy_u8` and 19.56× on `fill_u32`. GCC -O3 is 83.36× and 19.54×. The fastest samples are very short. Buster moves one byte and branches twice on each copy iteration. After a distance check Clang moves four YMM registers per 128 bytes. See [the two loops](assembly/main.k_copy_u8) and [the vector path](assembly/clang2.k_copy_u8). These are opportunities, excluded from every whole-program statistic.

## Compiler work

The sweep below is the whole-compile result. Here the question is what costs cycles. [The paired profile](compiler/paired-p1.log) names main `rebase` to distinguish a fresh copy. Each driver first produced a verified `.o` and then ran uninstrumented -O2 builds under `perf stat -r 9` on SQLite. The user events below are from one compiler layout. The [census](compiler/sql-census) counts 686,546 expanded tokens, 542,541 in function bodies excluding their braces. Initializer and declaration work is included.

| Metric | main | p1 |
|---|---:|---:|
| User cycles | 195,993,147 | 192,634,720 |
| Instructions | 406,032,718 | 397,276,642 |
| Branches | 57,625,204 | 56,385,490 |
| Branch misses | 2,740,444 | 2,711,507 |
| User cycles / expanded token | 285.48 | 280.59 |
| Instructions / expanded token | 591.41 | 578.66 |
| Branch misses / expanded token | 3.992 | 3.949 |
| IPC | 2.072 | 2.062 |
| L2 data accesses | 5,174,837 | 5,015,564 |
| Instruction cache miss event | 21,487,517 | 21,820,805 |
| Op cache miss event | 34,566,841 | 34,585,959 |
| Minor faults | 1,005 | 996 |

The instruction-cache event rose 1.55% while cycles fell 1.71%. There is no claim of a front-end cache win. PMU names and attributes are in [the main log](compiler/rebase.sqlite.attrs) and [the candidate log](compiler/p1.sqlite.attrs). Separate recordings sample user cycles, instructions and branch misses. Grouping by symbol prefix gives the following approximate cycles per expanded token. Inlining moves work across the boundaries. The residual includes lexing, parsing, emission not matched by prefix, startup and unmapped samples. Sample counts are too small to interpret sub-cycle differences per token as a stage result.

| Function prefixes | main | p1 |
|---|---:|---:|
| wf_b2_ | 102.05 | 99.43 |
| wf_opt_emit, wf_ke_, wf_opt_enc | 28.47 | 26.29 |
| wf_opt_lower, wf_sink_, wf_b1_, wf_inl_, wf_hts_, wf_opt_ssa, wf_ssa_ | 87.98 | 88.83 |
| Other | 66.98 | 66.03 |

On main, 1,325 of 23,263 samples were in `wf_b2_soa_match`, 1,035 in `wf_opt_emit_func`, 951 in the home-write fixed point and 806 in `wf_ke_ops`. A 2× speedup confined to matching could save only about 2.85% of these cycles. Avoiding rows altogether goes after multiple stages at once. The repeated live-read computation and encoding are still of interest.

For a separate count of work, the B1 test driver serializes the whole module and the same verified B2 test executable consumes both dumps. This isolates differences in B1's products. The control dump here is from main at 64f3782a4, after the addition of the opt-in periodic loop experiment, disabled throughout. See [base](compiler/b1-base), [p1](compiler/b1-p1same) and [B2](compiler/b2-stat). These tests use no pass timings from the build host.

| Translation unit | B1 rows | Blocks | Virtual ops | Physical ops | Edge ops | Spill stores | Reloads | Folded reloads |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| sqlite3.c | 276829 → 268349 | 44128 → 41505 | 210089 → 198968 | 221552 → 210369 | 4804 → 3108 | 4186 → 4146 | 9631 → 9581 | 551 → 550 |
| lvm.c | 17311 → 17175 | 1466 → 1426 | 8152 → 7969 | 8998 → 8815 | 200 → 168 | 145 → 145 | 205 → 205 | 27 → 27 |
| raddbg_main.c | 980304 → 967118 | 98043 → 93994 | 644324 → 626817 | 685879 → 668405 | 10077 → 7336 | 10346 → 10344 | 13672 → 13673 | 1821 → 1822 |

The 18 critical-edge stubs in SQLite disappeared. Reload counts barely changed. On raddbg there is one more reload and one more folded reload. The branch change does little to address stack pressure.

## Correctness and exclusions

* [The gate logs](checks) cover the default `wf_gates` set and TSan, Csmith, number, gen, MSan and equiv. The first run stopped at RAD because the cloud link environment lacked libGL. The rerun starting there hit the 120-second limit for the sanitizer B2 executable under load. With the headers and libraries installed and no simultaneous build, the remaining gates passed at their usual limits. We retained the failed logs too. In the first self gate both `atomic_rmw` binaries timed out and the gate accepted the matching statuses. [Running those exact binaries separately](checks/atomic-recheck) gave exit 0 and matching answers. This requires a separate harness fix.
* [M0 main](checks/m0-main) and [M0 p1](checks/m0-p1) run `wf_opt_bench --check-m0` with the optimizing driver through the `--wf-cc` slot. The printed label is hardcoded. The driver receives `-O2 --opt-strict --opt-verify`. All 28 loops, T1–T5 incl. legality, C17 and guard pages, the SQLite verification hash and five Lua scripts over three link orders passed. The larger timed SQLite workload independently checked hash `5023208 ed0917c807661e420b1e89d9398a5a5984abccaf5ad8f397`.
* [Generated Boolean expressions](kit/scdiff.c) test short-circuit side effects, nested operators and control contexts. Sixteen sets of 160 functions over 32 inputs give 81,920 combinations. [Clang with UBSan, GCC -O2 and both optimizing levels](checks/diff-p1) agree on the return values and evaluation traces.
* The [1,400-seed YARPGen run](checks/p1.yarpgen) returned a nonzero harness status. At each of four levels the 1,118 compared cases had 1,094 matches, 24 listed refusals, no wrong or malformed results. There were 277 no-program cases and five timeouts. Eight expected entries were missing because seeds 86 and 108 timed out on this host even [alone](checks/p1.86.yarpgen). Both programs have more than 5 GiB of BSS. [Direct compilation](checks/yp-limits-p1) reproduced the size diagnosis at every level. [The unmodified harness on CPU 2](checks/ypcheck-p1) completed seeds 86–108 with eight listed refusals, no new or missing failures and no timeout. That run used the installed Clang 23.1.1. No timeout or no-program case is counted as a pass.
* An exploratory GCC build of RAD with strict aliasing produced a different RDI. All reported arms compile RAD with strict aliasing disabled and check the same outputs. One sampling attempt compared PDBs produced at different paths. The PDB embeds that path, so the complete link profiling set was redone at one path. All timed comparisons within each lock used the same path and compared the EXE, PDB and RDI bytes. Path differences can also change the hashes between locks.


## Cold compilation

The [official sweep](sweep/report.md) passed for `buster-wf-opt -O2` on CPU 2 of the 9700X. The optimizing driver runs the full checks in a fresh process, one thread, writing standalone objects. Nothing is reused across runs. See the [build flags and placement audit](sweep/build.log), [manifest](sweep/manifest), [run log](sweep/run.log), [raw samples](sweep/raw), [absolute times by placement](sweep/pads.tsv) and [full precision summary](sweep/cold.tsv). The run log omits other sessions’ lock-wait messages. The manifest uses the sweep’s conventional filename `buster-wf-cc` for both drivers. Its first row, the build log and the report identify the optimizing path.

| Project | main ms | p1 ms | Speedup | Worst pad H/M | Main again |
|---|---:|---:|---:|---:|---:|
| sqlite3 | 37.502 | 36.820 | 1.0185× | 0.9834 | 0.9997 |
| shell | 10.961 | 10.642 | 1.0300× | 0.9730 | 1.0012 |
| lua33 | 18.799 | 18.721 | 1.0042× | 0.9983 | 0.9998 |
| musl1336 | 70.048 | 69.733 | 1.0045× | 1.0007 | 1.0010 |
| ctest220 | 6.333 | 6.286 | 1.0075× | 0.9985 | 1.0003 |
| raddbg | 110.930 | 110.167 | 1.0069× | 0.9944 | 0.9997 |
| radbin | 29.892 | 29.628 | 1.0089× | 0.9927 | 1.0000 |
| lnk | 50.557 | 50.332 | 1.0045× | 0.9967 | 0.9997 |
| geomean | – | – | 1.0106× | – | – |

The mean uses one speedup per project. Each speedup is the reciprocal of the official mean head/main wall-time ratio over eight placements. The times in ms are the arithmetic means of each arm’s placement estimates. The control compares two copies of main. The change won 63 of 64 comparisons, with musl at offset 1056 taking 0.072% longer. The worst ratio was below 1.01, so the protocol required no second round. The SQLite profile above used separate runs. Its cycle counts are diagnostic and are excluded from this table.
