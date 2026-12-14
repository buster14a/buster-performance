# Parser recovery views and binding replay

The measurement adds one 72-byte append after each scalar parser call in the four callers at `cc7d4ffb4`. On the Ryzen 7 9700X, the normal Release compiler ran the repository’s checker and binding suites under the exclusive lock with Clang 23.1.4. A separate local build reproduced every trace byte with the same Clang version. The trace records the caller, token count, scalar errors, diagnostic count, resource and classification flags, a hash of the token kinds, and a hash of every successful tree’s role, depth and parent columns.

| Suite | Calls | Passing checks |
| --- | ---: | ---: |
| bindings | 218 | 501,133 |
| attribute-recovery | 16,209 | 14,718 |
| malformed-calls | 26,290 | 10,539 |
| initializer-diagnostics | 1,960 | 6,642 |

| Caller | Calls | Tokens parsed | Calls reporting errors | Returned diagnostics |
| --- | ---: | ---: | ---: | ---: |
| edited prefix | 216 | 6,984 | 0 | 0 |
| resumed prefix | 23,055 | 1,038,537 | 11,925 | 13,171 |
| structure repair | 1,018 | 21,406 | 0 | 0 |
| checker driver recovery | 20,170 | 658,388 | 991 | 1,100 |
| binding replay | 218 | 158,206 | 0 | 0 |

All 1,018 structure repairs returned trees without syntax errors. Resumed prefixes returned errors on 11,925 views and the driver returned errors on another 991. These callers consume the repaired tree or its diagnostics. Binding replay also emits scope and declaration events. The trace counts that caller separately. All 44,677 calls completed without memory exhaustion, retyping or an undecided classification.

[Raw native traces, per-suite logs, source patch and verification script](native-recovery-views.tar.xz)

## Tree equivalence before repairing flagged declarations

Each nonbinding caller ran the existing AVX-512 kernels on padded copies of its recovery view in a private arena. This comparison bypassed the parser’s flagged-item and whole-unit repair step. For each accepted scalar tree, the probe compared every token’s role, depth and parent whenever the kernels returned a whole tree. All 44,459 native records matched an independent local run byte for byte and the checker and Clang suites passed on both computers. The binding suite emitted its original 218 census rows. It requires scope events and was excluded from the tree-only probe.

| Caller | Scalar result | Kernel result | Tree columns | Calls |
| --- | --- | --- | --- | ---: |
| edited prefix | valid | clean | equal | 216 |
| resumed prefix | invalid | flagged | uncompared | 5,677 |
| resumed prefix | invalid | whole | uncompared | 6,248 |
| resumed prefix | valid | clean | equal | 8,652 |
| resumed prefix | valid | flagged | different | 1,060 |
| resumed prefix | valid | flagged | equal | 1,418 |
| structure repair | valid | clean | equal | 1,018 |
| checker driver recovery | invalid | flagged | uncompared | 991 |
| checker driver recovery | valid | clean | equal | 15,948 |
| checker driver recovery | valid | flagged | different | 1,544 |
| checker driver recovery | valid | flagged | equal | 1,687 |

Here “clean” means that the kernels covered the whole view without flagging any token. “Flagged” means that the kernels produced tree columns and asked for selected declarations to be repaired. “Whole” means they asked for the complete input to be reparsed. The raw kernels reproduced all 1,018 structure-repair trees. They produced different columns on 1,060 valid resumed prefixes and 1,544 valid driver recovery views. The error-producing and whole-unit rows were counted without comparing partial trees. The ordinary parser’s diagnostic path still matters for those inputs.

[Native comparison records, suite logs, instrumentation and decoder](raw-vector-recovery-trees.tar.xz)

## Rebuilding structure repairs with the vector parser

The production candidate runs the ordinary vector grammar into the checker’s padded output columns, keeps interned custom attribute IDs, and restores the scratch arena before building the traversal. Native Clang-backed checker suites passed 10,539 malformed-call checks, 14,718 attribute-recovery checks and 6,642 initializer-diagnostic checks.

The microbenchmark times the complete tree rebuild on already prepared padded views, including resetting name meanings. Input preparation and traversal construction remain outside both timed regions. The baseline calls the existing scalar recovery parser on the same tokens and output columns. Each ratio divides candidate by baseline and takes the median of three paired rounds of 21 samples on the locked 9700X. Of 96 sizes, 45 met parity. Every nested-scope input and every seven-token function missed. This candidate remains experimental.

| Source family | Sizes at parity or faster | Minimum cycles/token ratio | Median | Maximum |
| --- | ---: | ---: | ---: | ---: |
| declaration | 16/24 | 0.3058 | 0.6293 | 3.3613 |
| record | 16/24 | 0.3453 | 0.7005 | 3.4914 |
| statement | 13/24 | 0.3057 | 0.8688 | 3.3739 |
| scopes | 0/24 | 1.8735 | 2.4036 | 2.9629 |

| Family | Size | Tokens | Core cycles/token ratio | Instructions/token ratio |
| --- | ---: | ---: | ---: | ---: |
| declaration | 0 | 7 | 3.3613 | 2.0492 |
| declaration | 1 | 10 | 2.7929 | 1.5995 |
| declaration | 2 | 13 | 2.3716 | 1.3128 |
| declaration | 3 | 16 | 2.0777 | 1.1133 |
| declaration | 4 | 19 | 1.8362 | 0.9675 |
| declaration | 5 | 22 | 1.6334 | 0.8544 |
| declaration | 7 | 28 | 1.3919 | 0.6976 |
| declaration | 8 | 31 | 1.2796 | 0.6386 |
| declaration | 15 | 52 | 0.8615 | 0.4044 |
| declaration | 16 | 55 | 0.8211 | 0.3846 |
| declaration | 17 | 58 | 0.8052 | 0.3670 |
| declaration | 31 | 100 | 0.6420 | 0.2869 |
| declaration | 32 | 103 | 0.6165 | 0.2793 |
| declaration | 33 | 106 | 0.5994 | 0.2722 |
| declaration | 63 | 196 | 0.5149 | 0.2235 |
| declaration | 64 | 199 | 0.5092 | 0.2205 |
| declaration | 65 | 202 | 0.5042 | 0.2175 |
| declaration | 127 | 388 | 0.4087 | 0.1745 |
| declaration | 128 | 391 | 0.4070 | 0.1733 |
| declaration | 129 | 394 | 0.4014 | 0.1722 |
| declaration | 255 | 772 | 0.3513 | 0.1481 |
| declaration | 256 | 775 | 0.3503 | 0.1476 |
| declaration | 511 | 1,540 | 0.3222 | 0.1347 |
| declaration | 1024 | 3,079 | 0.3058 | 0.1279 |
| record | 0 | 8 | 3.4914 | 2.1004 |
| record | 1 | 11 | 2.9800 | 1.6712 |
| record | 2 | 14 | 2.4883 | 1.3907 |
| record | 3 | 17 | 2.1315 | 1.1930 |
| record | 4 | 20 | 1.9090 | 1.0439 |
| record | 5 | 23 | 1.7551 | 0.9284 |
| record | 7 | 29 | 1.4452 | 0.7613 |
| record | 8 | 32 | 1.3162 | 0.6983 |
| record | 15 | 53 | 0.8982 | 0.4479 |
| record | 16 | 56 | 0.8787 | 0.4260 |
| record | 17 | 59 | 0.8615 | 0.4066 |
| record | 31 | 101 | 0.7070 | 0.3194 |
| record | 32 | 104 | 0.6940 | 0.3109 |
| record | 33 | 107 | 0.6787 | 0.3029 |
| record | 63 | 197 | 0.5801 | 0.2497 |
| record | 64 | 200 | 0.5671 | 0.2462 |
| record | 65 | 203 | 0.5574 | 0.2429 |
| record | 127 | 389 | 0.4564 | 0.1955 |
| record | 128 | 392 | 0.4522 | 0.1942 |
| record | 129 | 395 | 0.4478 | 0.1928 |
| record | 255 | 773 | 0.3968 | 0.1661 |
| record | 256 | 776 | 0.3948 | 0.1655 |
| record | 511 | 1,541 | 0.3682 | 0.1511 |
| record | 1024 | 3,080 | 0.3453 | 0.1435 |
| scopes | 0 | 9 | 2.9629 | 1.7428 |
| scopes | 1 | 11 | 2.7478 | 1.5188 |
| scopes | 2 | 13 | 2.4204 | 1.3508 |
| scopes | 3 | 15 | 2.2074 | 1.2186 |
| scopes | 4 | 17 | 2.0460 | 1.1125 |
| scopes | 5 | 19 | 1.8735 | 1.0254 |
| scopes | 7 | 23 | 2.3496 | 1.1266 |
| scopes | 8 | 25 | 2.5338 | 1.1217 |
| scopes | 15 | 39 | 2.2356 | 0.9276 |
| scopes | 16 | 41 | 2.3134 | 0.9360 |
| scopes | 17 | 43 | 2.4523 | 0.9608 |
| scopes | 31 | 71 | 2.2141 | 0.8374 |
| scopes | 32 | 73 | 2.3933 | 0.8824 |
| scopes | 33 | 75 | 2.4679 | 0.9029 |
| scopes | 63 | 135 | 2.3535 | 0.8502 |
| scopes | 64 | 137 | 2.4234 | 0.8724 |
| scopes | 65 | 139 | 2.4703 | 0.8821 |
| scopes | 127 | 263 | 2.4780 | 0.8227 |
| scopes | 128 | 265 | 2.5141 | 0.8345 |
| scopes | 129 | 267 | 2.5279 | 0.8399 |
| scopes | 255 | 519 | 2.3780 | 0.8079 |
| scopes | 256 | 521 | 2.4114 | 0.8141 |
| scopes | 511 | 1,031 | 2.3918 | 0.8004 |
| scopes | 1024 | 2,057 | 2.3957 | 0.7982 |
| statement | 0 | 7 | 3.3739 | 2.0492 |
| statement | 1 | 9 | 2.9657 | 1.7428 |
| statement | 2 | 11 | 2.7267 | 1.5170 |
| statement | 3 | 13 | 2.4079 | 1.3440 |
| statement | 4 | 15 | 2.2516 | 1.2057 |
| statement | 5 | 17 | 2.0013 | 1.0903 |
| statement | 7 | 21 | 1.7572 | 0.9220 |
| statement | 8 | 23 | 1.6634 | 0.8548 |
| statement | 15 | 37 | 1.1369 | 0.5664 |
| statement | 16 | 39 | 1.0898 | 0.5403 |
| statement | 17 | 41 | 1.0373 | 0.5161 |
| statement | 31 | 69 | 0.8723 | 0.4134 |
| statement | 32 | 71 | 0.8653 | 0.4025 |
| statement | 33 | 73 | 0.8436 | 0.3918 |
| statement | 63 | 133 | 0.6196 | 0.2763 |
| statement | 64 | 135 | 0.6080 | 0.2724 |
| statement | 65 | 137 | 0.6006 | 0.2684 |
| statement | 127 | 261 | 0.4598 | 0.1971 |
| statement | 128 | 263 | 0.4676 | 0.1956 |
| statement | 129 | 265 | 0.4510 | 0.1941 |
| statement | 255 | 517 | 0.3697 | 0.1552 |
| statement | 256 | 519 | 0.3682 | 0.1546 |
| statement | 511 | 1,029 | 0.3311 | 0.1336 |
| statement | 1024 | 2,055 | 0.3057 | 0.1227 |

[Exact fixture sources, compiler patch, correctness and counter logs](complete-vector-repair-sizes.tar.xz)

## Constructing simple structure-repair trees in token packets

At compiler `c098353b6` the checker builds complete repair trees directly for function bodies with declarations and literal statements, including nested braces, and for named structures with ordinary integer members. The native diagnostic suites took this route on 668 of 1,018 actual repair calls. The remaining 350 retained the original parser. Through the normal compiler, all 25 malformed translation units reproduced their exit status, stdout and diagnostics. Three checker-driver suites with Clang passed 31,899 checks on the 9700X. The full checker passed 838,262 checks on the development host using Clang 23.1.4.

Each of 2,533 generated token sequences ran under GNU17, C23 and C89. The result flags, name meanings, diagnostics, roles, parents and depths matched the original recovery parser on every input, including partial trees on errors. Three faults changed an item parent, the enclosing block, or acceptance of a literal as a structure member. The differential fixture detected all three.

On the locked 9700X the benchmark compares complete calls into the repair parser, including preparing name meanings on both sides. The results give the median paired ratio of cycles per token in three rounds of 21 interleaved passes at each size.

| Family | Sizes at parity or faster | Minimum | Median | Maximum |
| --- | ---: | ---: | ---: | ---: |
| declaration | 24/24 | 0.0235 | 0.0589 | 0.2876 |
| record | 24/24 | 0.0272 | 0.0658 | 0.3400 |
| scopes | 24/24 | 0.0102 | 0.0610 | 0.2853 |
| statement | 24/24 | 0.0180 | 0.0705 | 0.2887 |

[Patches, original and repaired outputs, corpus measurements and fixtures](direct-structure-repair-trees.tar.xz)

## Complete compiler processes with direct structure recovery

The recovery change reproduced all 2,742 debug objects, diagnostics and standard output over two tiers. Each cell is the change in user cycles relative to the parent, using five paired rounds of three complete compiler processes on the locked 9700X.

| Revision | Tier | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| `c098353b6` | tier0 | -0.178% | +0.036% | -0.019% |
| `c098353b6` | tier1 | +0.045% | +0.021% | -0.039% |

[Object manifests, compiler invocations and process counters](direct-tree-compiler-processes.tar.xz)

## Compiler processes with vector validation of a final brace

The recovery change reproduced all 2,742 debug objects, diagnostics and standard output over two tiers. Each cell is the change in user cycles relative to the parent, using five paired rounds of three complete compiler processes on the locked 9700X.

| Revision | Tier | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| Vector kernels for a final brace | tier0 | +0.096% | -0.083% | -0.050% |
| Vector kernels for a final brace | tier1 | +0.274% | +0.098% | +0.159% |

[Object manifests, compiler invocations and process counters](final-brace-vector-compiler-processes.tar.xz)

## Checking a missing final brace with the vector grammar

The ordinary vector grammar recognized all 350 remaining final-brace repairs after the existing path handled 668 calls. All 25 malformed translation units reproduced the original exit status, output, and diagnostics. The three checker-driver suites passed 31,899 checks. Three paired rounds of 21 passes on the locked 9700X gave the cycles-per-token ratios below. The candidate missed 32 of 192 sizes and stays experimental.

| Repair shape | Sizes at or below parity | Median ratio | Maximum ratio |
| --- | ---: | ---: | ---: |
| arguments | 13/24 | 0.906 | 2.161 |
| attributes | 17/24 | 0.590 | 2.155 |
| call | 18/24 | 0.517 | 2.133 |
| declaration | 24/24 | 0.061 | 0.289 |
| prefix | 16/24 | 0.619 | 2.902 |
| record | 24/24 | 0.068 | 0.335 |
| scopes | 24/24 | 0.065 | 0.287 |
| statement | 24/24 | 0.079 | 0.293 |

[Input sources, patches, suite outputs, and every timing row](final-brace-shapes.tar.xz)

## Reusing the parsed body after a recovery edit

The existing simple declaration rule handled 668 calls. The resumed parser retained the completed body for the remaining 350 calls, including all four observed tree sizes. A separate replay parsed every one of those 350 bodies from scratch and compared all roles, parents, depths and meanings. The three Clang 23.1.4 checker suites passed 31,899 checks, and all 25 malformed translation units kept their status and both output streams. The broader recovery oracle found zero differences across 96,937 views.

Each native comparison used three paired rounds of 21 passes on the locked Ryzen 7 9700X. Reserving space in the original parse won all 192 size comparisons. Reusing the columns of an actual prefix view also won all 192. Allocating a separate mapping on demand lost 16 small sizes. Reusing the original tree's measured table extent and allocating only when that extent is insufficient recovered all 192 wins.

| Storage and caller | Sizes at or below parity | Slowest ratio to scalar cycles/token |
| --- | ---: | ---: |
| Reserved at original parse | 192/192 | 0.828 |
| Reused prefix columns | 192/192 | 0.583 |
| Separate allocation on demand | 176/192 | 1.212 |
| Existing table extent first | 192/192 | 0.865 |

All 2,742 ordinary debug objects and diagnostic streams matched. The complete-process change for the variant that reserves at the original parse is below. Five cells used more user cycles than the parent.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.045% | +0.229% | +0.047% |
| tier1 | +0.236% | +0.166% | -0.019% |

[Native timings, inputs, oracle comparisons, manifests and implementation patches](resumed-and-completed-body-views.tar.xz)

## Completed bodies with a bounded address space

Commit `934dade20` retains a finished function body only when the recovery edit inserts its single missing closing brace. A resumed prefix lends unused tree columns. A full parser can use the measured extent of its allocated tree tables. Under a capped address space it leaves a repair to the original route if those columns have insufficient room.

The production compiler and its instrumented build both passed 31,901 checker-driver checks on the locked 9700X. This includes replay into independent storage after moving the original parser. The measured code handled all 1,018 structure repairs, including the 350 completed bodies. On the development machine all 25 original malformed sources reproduced exit status and both compiler streams.

| Input family | Sizes at or below scalar cycles/token | Median ratio | Slowest ratio |
| --- | ---: | ---: | ---: |
| arguments | 24/24 | 0.638 | 0.782 |
| attributes | 24/24 | 0.588 | 0.754 |
| call | 24/24 | 0.577 | 0.756 |
| declaration | 24/24 | 0.078 | 0.376 |
| prefix | 24/24 | 0.604 | 0.806 |
| record | 24/24 | 0.089 | 0.428 |
| scopes | 24/24 | 0.089 | 0.371 |
| statement | 24/24 | 0.102 | 0.405 |

Each size uses three paired runs of 21 passes per executable. The resource-limit comparison rebuilt the exact parent in the same worktree with identical settings. All 119 invocations kept the same exit status and 118 kept byte-identical streams. At 384 MiB, the 16,384-declaration case reported the same fatal preprocessing allocation error, with a different requested byte count in the diagnostic note. At 96 and 192 MiB both executables terminated at startup on all 17 inputs.

The preceding table-reuse implementation, before the bounded-address-space guard, reproduced 2,742 debug objects and both compiler streams. Five paired rounds of three processes gave these changes in user cycles.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.090% | -0.018% | -0.078% |
| tier1 | +0.124% | -0.023% | -0.056% |

[Raw per-size counters, parser tests, memory-limit diagnostics, source changes and complete-process measurements](completed-bodies-bounded-address-space.tar.xz)

## Complete compiler processes with completed-body recovery

Each implementation reproduced 2,742 debug objects and both compiler streams over two tiers. The 25 malformed sources kept their exit status, diagnostic stream and standard output on the 9700X. Each whole-compiler cell gives the median paired change in user cycles across five rounds of three processes.

### Published implementation at `934dade20`

All 192 size comparisons beat scalar. The slowest median ratio was 0.80554.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.180% | -0.565% | -0.057% |
| tier1 | +0.553% | +0.158% | -0.067% |

### Out-of-line allocation and limit check

All 192 size comparisons beat scalar. The slowest median ratio was 0.76282.

| Tier | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | +0.079% | -0.213% | -0.310% |
| tier1 | +0.138% | +0.139% | +0.149% |

[Counter samples, output comparisons, tests and measurement scripts](completed-body-compiler-processes.tar.xz)

## Whole compiler with compact completed-body ownership

The recovery parser stores one spare-storage flag. The private recovery columns are contiguous and share an allocation. All 2,742 debug objects, diagnostics and standard output matched the reference over both configurations. Each entry gives the change in user cycles on the locked Ryzen 9700X. Each of five paired rounds compared the median of three fresh compiler processes.

| Configuration | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| tier0 | -0.012% | -0.288% | -0.127% |
| tier1 | +0.231% | +0.059% | +0.233% |

[Counter samples, output comparisons, tests and measurement scripts](whole-compiler-compactbody.tar.xz)

## Compact recovery ownership across malformed functions and limits

The compact ownership representation handled all 1,018 observed repairs. It built 668 simple views and reused 350 completed bodies. All 31,901 native checker assertions passed. The 25 malformed sources kept identical output, diagnostics and status. Every one of 192 sizes used fewer repair cycles per token across three paired rounds. The worst median ratio was 0.78304. Under address-space limits from 96 MiB through 8 GiB, all 119 exit statuses and 118 pairs of diagnostic streams matched. At 384 MiB the 16,384-declaration input reported a different allocation size in the same fatal diagnostic. The three Tier 1 whole-compiler results above still exceed the reference.

[Counter samples, output comparisons, tests and measurement scripts](compact-body-validation.tar.xz)

## Recovery tree equality and deferred storage bounds

The 9700X ran both recovery implementations and the original repair on 192 generated inputs in three rotating rounds, 21 timed passes per input and build. Every comparison also checked the complete recorded role, depth, parent and name-meaning columns. Their 822,306 bytes were identical across all nine runs. Measurements include preparing and applying the repair inside the benchmark. The submitted version is `67f7eb12b`. The second version defers checking the space available for a saved body until recovery is attempted.

| Implementation | Input family | Sizes at or below original | Median cycle ratio | Largest ratio (input size) |
| --- | --- | ---: | ---: | ---: |
| Submitted | arguments | 24/24 | 0.64111 | 0.75452 (2) |
| Submitted | attributes | 24/24 | 0.58569 | 0.76768 (0) |
| Submitted | call | 24/24 | 0.59052 | 0.75640 (0) |
| Submitted | declaration | 24/24 | 0.07690 | 0.36720 (0) |
| Submitted | prefix | 24/24 | 0.60900 | 0.80026 (1) |
| Submitted | record | 24/24 | 0.08981 | 0.43061 (0) |
| Submitted | scopes | 24/24 | 0.08610 | 0.36447 (0) |
| Submitted | statement | 24/24 | 0.10164 | 0.39430 (0) |
| **Submitted** | **All** | **192/192** | **0.48020** | **0.80026** |
| Defer room check | arguments | 24/24 | 0.58760 | 0.65267 (0) |
| Defer room check | attributes | 24/24 | 0.56092 | 0.65882 (0) |
| Defer room check | call | 24/24 | 0.55996 | 0.65362 (0) |
| Defer room check | declaration | 24/24 | 0.07922 | 0.41704 (0) |
| Defer room check | prefix | 24/24 | 0.57447 | 0.67363 (0) |
| Defer room check | record | 24/24 | 0.09001 | 0.43776 (0) |
| Defer room check | scopes | 24/24 | 0.08228 | 0.35780 (0) |
| Defer room check | statement | 24/24 | 0.09960 | 0.37746 (0) |
| **Defer room check** | **All** | **192/192** | **0.48483** | **0.67363** |

Each compiler passed 31,901 Clang-backed driver checks for malformed calls, attributes and initializer diagnostics. The separate virtual-memory-limit comparison made 119 invocations per compiler and found identical outcomes and diagnostic streams for the two candidates. All three builds, including the reference, terminated by signal 11 in 34 invocations at 96 or 192 MiB.

[Counter samples, output comparisons, tests and measurement scripts](current-repair-widths-and-limits.tar.xz)

## Whole compilation with deferred storage checks

Five paired rounds of three complete processes per build compared the original compiler with both versions of missing-brace recovery. Each reproduced the 2,742 debug objects, standard output and diagnostics. Each cell is the median percentage change in retired user cycles against the original in that round.

| Recovery | Tier | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| Submitted repair | tier0 | -0.338% | -0.803% | -0.472% |
| Submitted repair | tier1 | +0.238% | +0.035% | +0.553% |
| Defer storage check | tier0 | -0.526% | -0.029% | -0.301% |
| Defer storage check | tier1 | +0.097% | -0.099% | +0.456% |

[Counter samples, output comparisons, tests and measurement scripts](recovery-compilers-current.tar.xz)

## Complete compilations at four executable placements

On revision `934dade20`, each round used the compiler harness’s overall median of 24 fresh process measurements per label across four linker placements and two binary copies. The unchanged control used all four parent placements. Each column reports the cycle change from the same round’s parent median. The last two columns take the median of the three round ratios.

| Configuration | Round 1 | Round 2 | Round 3 | Candidate median | Parent control median |
| --- | ---: | ---: | ---: | ---: | ---: |
| tier0-lua | +0.058% | +0.040% | -0.284% | +0.040% | -0.092% |
| tier0-musl | +0.038% | -0.466% | +0.215% | +0.038% | -0.041% |
| tier0-sqlite | +0.736% | -0.018% | +0.577% | +0.577% | +0.484% |
| tier1-lua | -0.072% | +0.100% | -0.202% | -0.072% | -0.015% |
| tier1-musl | -0.000% | -0.243% | +0.042% | -0.000% | +0.017% |
| tier1-sqlite | -0.234% | -0.273% | -0.058% | -0.234% | -0.072% |

[Counter samples, output comparisons, tests and measurement scripts](four-compiler-placements-3704.tar.xz)

## Balanced project builds and missing-brace commands on the submitted recovery revision

The submitted recovery compiler at `934dade201e659fa201e1cd8312c80af199f566f` was merged independently onto main `e7f9c792e484fcf47113e4988b312b11b6b0a9e4` (tree `b71b7e7c37ea6692990a564f65037484aac3fb01`). It reproduced all 2,742 ordinary debug objects and both compiler streams, passed 31,901 Clang-backed checks and matched all 28 diagnostic commands on exit status, output and diagnostics. Those include all 25 parse- and designator-recovery sources plus three missing-brace inputs.

Each executable had two aliases. Four locked Ryzen 7 9700X rounds moved each alias into every position and timed four runs per alias and workload per round. Each figure is the geometric mean of the four per-round candidate-to-baseline ratios. The alias comparison uses the two names of the unchanged main executable. The last column gives the full range across rounds.

| Workload | Elapsed time | User cycles | Main alias cycles | Candidate cycle range |
| --- | ---: | ---: | ---: | ---: |
| Tier 0 Lua | -0.220% | +0.173% | -0.153% | -0.222% to +0.555% |
| Tier 0 SQLite | +0.620% | -0.061% | +0.245% | -0.245% to +0.151% |
| Tier 0 musl | +0.166% | -0.059% | +0.042% | -0.630% to +0.492% |
| Tier 1 Lua | +0.152% | +0.495% | +0.032% | +0.387% to +0.597% |
| Tier 1 SQLite | +0.434% | +0.456% | -0.024% | +0.357% to +0.620% |
| Tier 1 musl | +0.296% | +0.269% | +0.055% | +0.048% to +0.402% |
| Missing brace after 8 expressions | -0.112% | +1.479% | -0.004% | -19.463% to +27.357% |
| Missing brace after 1,024 declarations | +1.223% | -5.647% | -0.432% | -9.590% to -0.749% |
| Missing brace after 8,192 expressions | -5.773% | -7.833% | -0.361% | -8.743% to -6.962% |

[Counter samples, output comparisons, tests and measurement scripts](submitted-recovery-project-crossover.tar.xz)

## Recovery builds with fresh executable copies and a baseline control

Each timed command ran on the same 9700X core. Before each of 3 independently locked rounds, the runner created two fresh, byte-identical executable files for main and for each PR. It copied the files without reflinks and verified every copy with `cmp`. Separately, two labels invoked the original main executable, the same inode that hosted the timing driver. Every build rotated through every position in each half of the launch order. Each alias ran four complete processes per workload. The archive includes every timing sample, the copy checks and the inode identities.

Both values in each cell compare against the mean of the two fresh baseline copies. The first is elapsed time and the second is user cycles. Figures are geometric means of paired round ratios. The timing-executable column compares an unmodified baseline to its own copies.

| Workload | Timing executable | Parser recovery |
| --- | ---: | ---: |
| Tier 0 Lua | -0.278% / +0.144% | +7.341% / +0.313% |
| Tier 0 SQLite | +1.106% / -0.339% | +0.601% / -0.090% |
| Tier 0 musl | -1.431% / -0.194% | -0.533% / -0.133% |
| Tier 1 Lua | -0.973% / +0.040% | -0.143% / +0.302% |
| Tier 1 SQLite | -0.776% / +0.010% | -0.484% / +0.154% |
| Tier 1 musl | +0.159% / -0.024% | +0.793% / +0.087% |
| Missing brace after 8 expressions | -13.178% / -23.085% | -17.004% / +1.387% |
| Missing brace after 1,024 declarations | -9.753% / +0.375% | +10.332% / -4.292% |
| Missing brace after 8,192 expressions | -14.287% / -1.288% | -25.939% / -9.410% |

### Combined cost of the six ordinary builds

Each project and tier contributes one complete build. The last two columns compare the two executable aliases of each unchanged binary.

| Change | Elapsed time | User cycles | Baseline alias, cycles | Candidate alias, cycles |
| --- | ---: | ---: | ---: | ---: |
| Timing executable | -0.504% | -0.042% | -0.179% | -0.010% |
| Parser recovery | +0.139% | +0.095% | -0.179% | +0.169% |

### Round variation in user cycles

Each cell gives the number of rounds in which the measured compiler took more cycles than the fresh baseline, followed by its full range. The baseline-copy column shows the median absolute difference between two fresh copies of the same binary.

| Workload | Baseline copies | Timing executable | Parser recovery |
| --- | ---: | ---: | ---: |
| Tier 0 Lua | 0.181% | 2/3 (-0.203% to +0.604%) | 3/3 (+0.264% to +0.369%) |
| Tier 0 SQLite | 0.269% | 0/3 (-0.479% to -0.256%) | 2/3 (-0.400% to +0.102%) |
| Tier 0 musl | 0.697% | 1/3 (-0.644% to +0.294%) | 1/3 (-0.394% to +0.314%) |
| Tier 1 Lua | 0.074% | 2/3 (-0.053% to +0.100%) | 3/3 (+0.160% to +0.493%) |
| Tier 1 SQLite | 0.066% | 1/3 (-0.015% to +0.055%) | 3/3 (+0.095% to +0.192%) |
| Tier 1 musl | 0.271% | 2/3 (-0.266% to +0.117%) | 2/3 (-0.281% to +0.473%) |
| Missing brace after 8 expressions | 2.667% | 0/3 (-35.935% to -2.206%) | 2/3 (-1.727% to +3.630%) |
| Missing brace after 1,024 declarations | 1.113% | 2/3 (-2.608% to +3.779%) | 0/3 (-7.263% to -1.400%) |
| Missing brace after 8,192 expressions | 5.331% | 2/3 (-6.095% to +2.259%) | 0/3 (-10.235% to -7.789%) |

[Counter samples, output comparisons, tests and measurement scripts](recovery-fresh-executable-placements.tar.xz)
