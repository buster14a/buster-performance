# Collect macro arguments across preprocessing contexts

The baseline collects tokens one at a time when an invocation crosses a context or directive boundary, goes beyond the bounded fast scan, or drops comments under `-C`. The corpus census counts nonempty visits in the actual collector. The four columns give visits and tokens in parentheses. [Compiler baseline](https://github.com/buster14a/buster/tree/0a2c3034cf6093cda0f461e519ceb04484739259) · [Issue #3438](https://github.com/buster14a/buster/issues/3438)

| Input | File macro | File builtin | Buffer macro | Buffer builtin |
| --- | ---: | ---: | ---: | ---: |
| sqlite | 0 (0) | 0 (0) | 0 (0) | 77 (181) |
| lua | 6 (81) | 0 (0) | 8 (135) | 2662 (6427) |
| musl | 2 (9) | 0 (0) | 2209 (26138) | 0 (0) |
| normal | 7 (205) | 0 (0) | 0 (0) | 0 (0) |
| comments | 9 (494) | 0 (0) | 0 (0) | 0 (0) |


The first candidate copies an uninterrupted argument prefix up to 64 tokens at a time. The second uses prefix depths to include nested parentheses and commas in the same copy, and compresses the retained file tokens in comment mode. The final prototype also invalidates the stack index through the normal reservation operation and honors token buffers without origin storage. The fixtures expand 64 calls across embedded directives at each of 75 body lengths from zero through 257. Each measurement compares median whole-preprocessor user cycles from five runs under the 9700X lock. Every measured source produced identical stdout and an empty diagnostic stream on both builds.

| Candidate | Shape | Sizes at or below baseline | Median ratio across sizes | Worst ratio |
| --- | --- | ---: | ---: | ---: |
| arg-runs | ordinary | 63/75 | 0.932 | 1.042 |
| arg-runs | macros | 62/75 | 0.945 | 1.085 |
| arg-runs | nested | 0/75 | 1.082 | 1.184 |
| arg-runs | comments | 0/75 | 1.098 | 1.268 |
| arg-balanced | ordinary | 60/75 | 0.946 | 1.065 |
| arg-balanced | macros | 60/75 | 0.948 | 1.116 |
| arg-balanced | nested | 43/75 | 0.943 | 2.002 |
| arg-balanced | comments | 33/75 | 1.010 | 1.120 |
| arg-final | ordinary | 59/75 | 0.951 | 1.073 |
| arg-final | macros | 58/75 | 0.951 | 1.106 |
| arg-final | nested | 56/75 | 0.952 | 1.113 |
| arg-final | comments | 28/75 | 1.015 | 1.146 |

The following whole-corpus changes are medians over five rounds of five runs each. Each candidate and baseline pair used the same driver flags and passed full stdout digest and stderr comparisons.

- arg-runs, sqlite, +1.128% user cycles.
- arg-runs, lua, +1.139% user cycles.
- arg-runs, musl, +0.044% user cycles.
- arg-balanced, sqlite, +0.715% user cycles.
- arg-balanced, lua, +1.210% user cycles.
- arg-balanced, musl, +0.209% user cycles.
- arg-final, sqlite, +0.545% user cycles.
- arg-final, lua, +1.345% user cycles.
- arg-final, musl, +0.544% user cycles.

The per-size results retain the scalar route on main. The archive contains compiler patches, census rows, input and timing drivers, raw per-size timings and output digests. [Reproduction and results](argument-scans.tar.xz)

## Argument separators and comment compression

The separator scan finds the first closing parenthesis or comma at the invocation's outer depth. The second variant compacts comments in packets and preserves token origins. The third writes the retained tokens, flags, values and origins directly. All three reproduced both compiler streams at 300 generated shape/length combinations and on Lua, SQLite and musl. Each passed 64 Clang comparisons in C17 and another 64 in C23.

Each size uses median user cycles across five locked 9700X processes, with a second baseline process as a control. The project results use the median of five paired rounds, five processes per executable per round. Every variant exceeded the scalar budget at some lengths, so the scalar collector remains.

| Candidate | Shape | Sizes at or below scalar | Median ratio | Worst ratio |
| --- | --- | ---: | ---: | ---: |
| separator | ordinary | 59/75 | 0.9400 | 1.2210 |
| separator | macros | 59/75 | 0.9381 | 1.0737 |
| separator | nested | 59/75 | 0.9331 | 1.0956 |
| separator | comments | 41/75 | 0.9956 | 1.0965 |
| commentpack | ordinary | 61/75 | 0.9401 | 1.0628 |
| commentpack | macros | 63/75 | 0.9389 | 1.0768 |
| commentpack | nested | 62/75 | 0.9375 | 1.0745 |
| commentpack | comments | 39/75 | 0.9982 | 1.1167 |
| compressargs | ordinary | 61/75 | 0.9379 | 1.0656 |
| compressargs | macros | 62/75 | 0.9363 | 1.0739 |
| compressargs | nested | 61/75 | 0.9401 | 1.0561 |
| compressargs | comments | 42/75 | 0.9907 | 1.1488 |

| Candidate | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| separator | +1.300% | +0.646% | +0.534% |
| commentpack | +1.170% | +0.428% | +0.327% |
| compressargs | +1.327% | +1.342% | +0.582% |

[Per-size samples, project outputs, Clang checks and reproduction scripts](argument-separators-and-comments.tar.xz)

## Variadic calls across 256 named parameters

The original preprocessor rejected a valid call with 256 named parameters. Its BZHI cutoff uses the low eight bits of the index, so a remaining count of 256 cleared all the separator bits. Commit `1bf06ee29` retains the whole separator mask when at least 64 boundaries remain in a packet. The original compiler diagnosed too few arguments on fixture 0423. The fixed Release compiler and Clang produced `0 255 731, 809`.

Clang and the fixed compiler agreed on all 302 generated calls across C17 and C23, covering 38 counts from 1 through 4,095. The cases cover direct calls, alias expansion, empty variadic tails and missing required arguments. The preprocessor suite passed all 423 catalogue cases and compared another 64 fuzz cases per dialect with Clang. It completed 4,800 child oracle invocations. The three new expected digests reproduced under two different temporary directory paths.

[Counter samples, output comparisons, tests and measurement scripts](variadic-named-parameter-count.tar.xz)

## Complete preprocessing across the argument depth limit

Two 64-token scanners for macro arguments remove the depth-63 limit. They keep the full nesting depth between packets and use byte prefix sums to locate the first closing delimiter and top-level commas within a packet. For sufficiently deep packets the net number of opens and closes determines the next depth. The count variant calculates the two populations before forming its prefix. The packet variant uses its existing prefix sum for shallow packets.

Each of 261 generated sources has 40 macro invocations at one of 87 depths, up to 4,097, in an outer, nested or variadic argument. Both candidates exactly reproduced the parent preprocessor output. Clang independently reproduced the expected replacement tokens. Each size ran four complete processes under each of four build labels, in three rotating rounds on the locked 9700X. The reference in a round is the mean of the medians for two labels of the same parent executable. Each cell uses the median candidate/reference ratio across rounds.

| Scanner | Argument | At or below parent, depths through 63 | At or below parent, depths above 63 | Median ratio | Largest ratio (depth) |
| --- | --- | ---: | ---: | ---: | ---: |
| depthcount | outer | 1/64 | 23/23 | 1.0205 | 1.1496 (0) |
| depthcount | nested | 0/64 | 1/23 | 1.0163 | 1.1819 (0) |
| depthcount | variadic | 1/64 | 23/23 | 1.0180 | 1.0339 (28) |
| depthpacket | outer | 5/64 | 23/23 | 1.0058 | 1.0845 (0) |
| depthpacket | nested | 6/64 | 4/23 | 1.0061 | 1.0893 (0) |
| depthpacket | variadic | 7/64 | 23/23 | 1.0059 | 1.0271 (54) |

The complete-preprocessing gate still has losing depths for both scanners. The raw archive includes individual process counters and the guard-page fixtures for the depth and delimiter arithmetic.

[Counter samples, output comparisons, tests and measurement scripts](deep-parentheses-complete-processes.tar.xz)

## Packets with ordered opening and closing parentheses

The comparison uses the corrected separator handling in the parent and in every candidate. Each compiler preprocessed 40 invocations per input at 87 depths from zero through 4,097, in each of the three macro configurations. Clang reproduced the expected tokens and all five Buster executables produced identical output. The measurements use three paired rounds of four full compiler processes per build, rotating the launch positions. Each reported ratio is relative to the corrected parent in the same round.

The general packet scanner carries nesting depth between packets. The open-only variant advances directly through a packet containing no right parenthesis. The one-way variant also handles a packet containing only closing parentheses. The one-peak variant recognizes a packet whose opens all precede its closes. The shortcut still has to identify the end of an argument and record each top-level separator in order.

| Scanner | Argument family | At or below parent through depth 63 | At or below parent above depth 63 | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: | ---: |
| deepfixed | outer | 18/64 | 23/23 | 1.0015 | 1.0487 |
| deepfixed | nested | 12/64 | 5/23 | 1.0062 | 1.0268 |
| deepfixed | variadic | 9/64 | 23/23 | 1.0028 | 1.2482 |
| openonly | outer | 23/64 | 23/23 | 0.9994 | 1.0263 |
| openonly | nested | 18/64 | 4/23 | 1.0032 | 1.0795 |
| openonly | variadic | 10/64 | 23/23 | 1.0046 | 1.3336 |
| oneway | outer | 10/64 | 23/23 | 1.0039 | 1.0694 |
| oneway | nested | 11/64 | 2/23 | 1.0064 | 1.0448 |
| oneway | variadic | 6/64 | 23/23 | 1.0081 | 1.5986 |
| onepeak | outer | 12/64 | 23/23 | 1.0027 | 1.0274 |
| onepeak | nested | 3/64 | 1/23 | 1.0089 | 1.0215 |
| onepeak | variadic | 15/64 | 23/23 | 1.0010 | 1.4574 |

All three specializations still have losing depths. Their independent depth-and-separator checks covered 200,000 sparse-address and protected-boundary cases for each of three seeds.

[Counter samples, output comparisons, tests and measurement scripts](monotone-depth-packets.tar.xz)

## Complete preprocessing across the argument capacity

All three compilers used the corrected variadic separator handling from #3713. The cases covered 85 counts from 1 to 4,096 in six macro families. At count 4,096 the variadic case uses 4,095 named parameters and a variadic slot. All 510 preprocessor outcomes, output streams and diagnostics matched across the three builds. Clang agreed on acceptance and on the expected replacement tokens for successful inputs. The two invalid families exercised excess arguments and unterminated invocations.

The four accepted families ran 20 calls per file, alternating a direct call and an alias. The 9700X measured four processes per build label in each of three rotating rounds. The reference is the average of the two medians of the same corrected parent in each round. The packet-depth build updates the nesting depth by packet. The argument-record build additionally writes starts and counts directly into the argument array. Each cell uses the median of three paired cycle ratios.

| Scanner | Macro family | Counts below 256 at or below parent | Counts from 256 at or below parent | Median ratio | Largest ratio (count) |
| --- | --- | ---: | ---: | ---: | ---: |
| Packet depth | used | 5/73 | 0/12 | 1.0109 | 1.3085 (1) |
| Packet depth | stringized | 1/73 | 0/12 | 1.0127 | 1.2202 (1) |
| Packet depth | pasted | 0/73 | 0/12 | 1.0110 | 1.3177 (1) |
| Packet depth | variadic | 4/73 | 3/12 | 1.0091 | 1.2450 (1) |
| Packet depth and argument records | used | 8/73 | 12/12 | 1.0332 | 1.1092 (1) |
| Packet depth and argument records | stringized | 8/73 | 12/12 | 1.0314 | 1.0461 (32) |
| Packet depth and argument records | pasted | 8/73 | 12/12 | 1.0412 | 1.2246 (1) |
| Packet depth and argument records | variadic | 9/73 | 12/12 | 1.0330 | 1.2535 (1) |

[Counter samples, output comparisons, tests and measurement scripts](corrected-argument-record-capacity.tar.xz)

## Packet writes to dense offsets and strided argument records

Both collectors write all top-level comma offsets present in a token packet. One compresses byte indices before widening, while the other compresses word positions in groups of sixteen. The fixed local array covers zero through 64 separators. The argument-record output covers 87 widths through 4,096. Each width includes flat, nested, mixed and variadic invocations. Three seeds per build passed 12,000 protected-page scans each, checking both output fields and neighboring storage. Each timing is the median of the paired ratios on three seeds on the locked 9700X. Short sparse records still exceed parity.

| Implementation | Output | Cases at parity | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Compressed bytes | Strided argument records | 206/348 | 0.9689 | 1.9408 |
| Compressed bytes | Local separator offsets | 238/260 | 0.6602 | 1.3134 |
| Compressed words | Strided argument records | 0/348 | 1.7146 | 2.8678 |
| Compressed words | Local separator offsets | 143/260 | 0.9820 | 1.3130 |

[Counter samples, output comparisons, tests and measurement scripts](grouped-separator-writes.tar.xz)

## Grouped parenthesis depths and expanded field stores

Within each 64-token packet, eight groups of eight maintain their own parenthesis prefix sums. The second implementation populates four strided argument fields per store. Each of two candidates and the parent passed 12,000 guarded scans on each of three seeds. Four invocation shapes cover up to 4,096 separators in the argument-record output and up to 64 in the local offset array. The 9700X still measured losses on short lists.

| Method | Output | Cases at parity | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Grouped depth | Argument records | 274/348 | 0.90637 | 1.95024 |
| Grouped depth | Local offsets | 240/260 | 0.64301 | 1.38225 |
| Strided field expansion | Argument records | 323/348 | 0.77026 | 1.35664 |
| Strided field expansion | Local offsets | 238/260 | 0.65421 | 1.38164 |

[Counter samples, output comparisons, tests and measurement scripts](grouped-depth-prefixes.tar.xz)

## Building raw argument endpoints from strided token bytes

The candidates form the low bytes of four argument end fields directly from ranked separator positions. The native guard checked argument counts through 4,096 across all three implementations and seeds. For four operand shapes, both variants reached parity on 555 of 608 independent record and local-array cases. Remaining losses included one top-level separator.

| Implementation | Destination | Cases at parity | Median ratio | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Permuted ranks | Records | 318/348 | 0.81870 | 1.40166 |
| Permuted ranks | Local separators | 237/260 | 0.68593 | 1.35922 |
| Permuted masks | Records | 318/348 | 0.81479 | 1.40107 |
| Permuted masks | Local separators | 237/260 | 0.68367 | 1.35922 |

[Counter samples, output comparisons, tests and measurement scripts](strided-source-field-packets.tar.xz)

## Writing sparse argument separators directly from their bit positions

The scanner computes the mask before the first closing parenthesis from its lowest set bit. For a packet with one separator the first variant stores its bit position directly. The second handles up to two separators by storing the first and last positions. Three independent seeds each passed 12,000 protected input and output cases per implementation, including every argument count from 0 through 4,096. On the 9700X the first variant beat or matched the original in 557 of 608 size, shape and storage combinations. Both variants still lost on short flat invocations.

| Variant | At parity | Median cycles / original | Largest ratio | Arguments, shape, local storage |
| --- | ---: | ---: | ---: | --- |
| First set bit | 557/608 | 0.74482 | 1.29344 | 2, 0, 0 |
| First and last set bits | 549/608 | 0.79083 | 1.30053 | 1, 0, 0 |

[Counter samples, output comparisons, tests and measurement scripts](sparse-separator-bit-ranks.tar.xz)

## Vector scanning of complete flat invocations

The first packet can finish the invocation when it contains a closing parenthesis with no preceding nested opener. Both variants classify that packet directly and check variadic bounds and caller capacity before writing. The first writes the first and last bit positions directly for up to two separators. Each passed 36,000 protected scans across three seeds. Its 579 passing size, shape and storage combinations improve on the preceding scanner’s 557. Short nested inputs still exceed parity.

| Separator stores | At parity | Median / original | Largest ratio | Separator count, shape, local storage |
| --- | ---: | ---: | ---: | --- |
| First and last bit for at most two fields | 579/608 | 0.77659 | 1.18259 | 0, 1, 1 |
| Packed byte positions throughout | 569/608 | 0.76589 | 1.28217 | 3, 3, 0 |

[Counter samples, output comparisons, tests and measurement scripts](complete-flat-invocations.tar.xz)

## Scanning nested arguments in the first token packet

Each scan returned the expected offsets on 80,000 independent arbitrary token runs and 12,000 guarded invocations per seed. The three seeds included unclosed calls, extra trailing tokens, variadic limits and every separator count up to 4,096. The 9700X measurements covered 608 combinations of count, shape and destination. Computing the nested depth in the initial packet reached parity in 602. All six misses wrote the separator offsets into argument records. The largest used 3.40% more ticks at 32 separators on a variadic call. Its median over all cases was 22.85% lower than the preceding implementation.

| Initial packet | At parity | Median ticks / original | Largest ratio |
| --- | ---: | ---: | ---: |
| Prefix depth | 602/608 | 0.77145 | 1.03396 |
| Parity with depth for further nesting | 601/608 | 0.77708 | 1.04476 |

[Counter samples, output comparisons, tests and measurement scripts](nested-first-packet.tar.xz)

## Complete preprocessing with a retained first packet

The experimental argument scan carries the delimiter depth and the positions already written when an invocation continues beyond its first 64 tokens. In a full Release build based on `c1d531dc1`, its preprocessed output and diagnostic streams matched main across 34 Lua files, SQLite and 1,336 musl files. The Clang-backed preprocessor suite ran 4,800 child processes. The variadic boundary checks covered direct calls, rescan, empty tails and invalid calls through 4,095 separators in C17 and C23. The isolated per-size gate for this revision runs separately on the 9700X.

[Counter samples, output comparisons, tests and measurement scripts](resumed-macro-projects.tar.xz)

## Native sizes after retaining the first argument packet

Retaining the first packet’s depth and separator positions reached parity in 607 of 608 native cases. Median cycles fell 26.82%. The remaining case was a flat invocation with four separators writing into argument records, at 1.05980 times the original. The contiguous destination passed at every measured size. Three seeds checked 80,000 arbitrary runs and 12,000 protected invocations apiece for each implementation.

| Implementation | At parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| Retain first packet | 607/608 | 0.73175 | 1.05980 |
| Retain first packet, shifted record fields | 596/608 | 0.72775 | 1.07512 |

[Counter samples, output comparisons, tests and measurement scripts](resumed-first-packet-native.tar.xz)

## Storing all four separator fields at the end of a packet

The variant that finishes a packet with an overlapping four-field store reached parity on all 608 isolated native comparisons, across flat, nested, mixed-depth and variadic invocations, with separate contiguous and argument-record destinations. Median cycles fell 26.97% against the expanded-capacity reference scan. The largest ratio was 0.97675. The reference already supports the wider separator range. This comparison measures the scanner only. Complete preprocessing against main is measured separately. All candidates passed the arbitrary and protected output checks through 4,096 separators.

| First-packet writer | At parity | Median cycle ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| frontfour | 606/608 | 0.73678 | 1.01346 |
| bitranks | 607/608 | 0.73227 | 1.01102 |
| lastfour | 608/608 | 0.73031 | 0.97674 |
| tailbit | 606/608 | 0.69834 | 1.01831 |

[Counter samples, output comparisons, tests and measurement scripts](overlapping-final-records.tar.xz)

## Writing final argument records directly in both callers

The 9700X comparison includes writing the complete argument records. The main reference accepts 796 of the 1,044 shapes, widths and caller layouts. The wider reference runs the same caller loops with the earlier expanded-capacity scanner. Each row below summarizes three paired seeds. The first implementation emits groups of three argument ranges. The second emits the first range of a packet using its first two separator positions before grouping the remaining ranges. Both cover dense commas and deep parentheses.

| Implementation | Reference | At parity or faster | Median cycle ratio | Largest cycle ratio |
| --- | --- | ---: | ---: | ---: |
| three | main | 796/796 | 0.45524 | 0.85110 |
| three | wide | 1043/1044 | 0.51300 | 1.00384 |
| first | main | 796/796 | 0.49585 | 0.80806 |
| first | wide | 1044/1044 | 0.56368 | 0.94682 |

The timing harness in this run still has the older, larger scan-state declaration. A repeat uses the integrated compiler’s 12-byte declaration. The complete Release compiler with first-range emission passed the Clang-backed preprocessor suite (4,800 child runs), variadic macro tests through 4,095 separators in C17 and C23, and byte comparisons of output and diagnostics on 1,371 Lua, SQLite and musl sources. Independent protected-record tests detected seven deliberately incorrect changes in the integrated implementation. Complete command timings run separately.

[Counter samples, output comparisons, tests and measurement scripts](direct-range-packet-comparisons.tar.xz)

## Checking the integrated 12-byte scan state at every argument width

The 9700X repeat extracted the scanner, final range write and 12-byte scan state from the respective complete compiler sources. Both record writers beat the current main scanner at all 796 widths and caller layouts it accepts, and the expanded-capacity reference at all 1,044. Each distribution uses the median of three paired seeds per input. For each implementation, three further seeds checked 45,000 complete collections against independent ranges at protected memory boundaries. The seven mutations test the first-range implementation.

| Writer | Reference | At parity or faster | Median cycle ratio | Largest cycle ratio |
| --- | --- | ---: | ---: | ---: |
| Three ranges | Main | 796/796 | 0.44491 | 0.81306 |
| Three ranges | Expanded capacity | 1044/1044 | 0.49047 | 0.95740 |
| First range then three | Main | 796/796 | 0.49657 | 0.79421 |
| First range then three | Expanded capacity | 1044/1044 | 0.56522 | 0.89357 |

[Counter samples, output comparisons, tests and measurement scripts](integrated-range-record-layout.tar.xz)

## Complete project preprocessing with final argument records

All three Release compilers reproduced main’s output and diagnostics across 34 Lua files, SQLite and 1,336 musl files on the 9700X. Five paired rounds used three fresh processes for each compiler label and an unchanged second main label. The first-range writer reduced median cycles by 0.732% on Lua, 0.951% on SQLite and 0.175% on musl.

| Writer | Project | Head vs main cycles | Unchanged control vs main cycles | Head vs main instructions |
| --- | --- | ---: | ---: | ---: |
| Final separator writes | Lua | -0.066% | -0.021% | -0.228% |
| Final separator writes | SQLite | -0.094% | -0.127% | -0.276% |
| Final separator writes | musl | -0.097% | +0.375% | -0.026% |
| Three argument ranges | Lua | -0.675% | -0.297% | -0.365% |
| Three argument ranges | SQLite | -0.658% | +0.577% | -0.460% |
| Three argument ranges | musl | -0.968% | +0.136% | -0.050% |
| First range then three | Lua | -0.732% | -0.127% | -0.405% |
| First range then three | SQLite | -0.951% | -0.112% | -0.477% |
| First range then three | musl | -0.175% | -0.031% | -0.053% |

[Counter samples, output comparisons, tests and measurement scripts](whole-preprocessor-range-writers.tar.xz)

## Complete commands across macro argument counts and depths

All 771 sources reproduced the unmodified compiler’s output, diagnostics and exit status. Clang agreed on acceptance and on the expected tokens for every valid source. On all 601 valid sources, three rotating rounds timed four new processes for main, the first-range compiler, and unchanged main under a second label. The first-range compiler met main on 111 of 601 complete commands. It missed all 87 nested alias depths. The second main label was also slower in every family median. These complete-command results keep the change below the per-size gate.

| Input family | Shape | At parity or faster | Head vs main cycles | Control vs main cycles | Head vs control cycles | Head vs main instructions |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| count | pasted | 16/85 | +8.946% | +4.725% | +3.281% | -0.968% |
| count | stringized | 16/85 | +8.444% | +4.837% | +2.914% | -0.995% |
| count | used | 18/85 | +8.243% | +4.965% | +2.670% | -1.027% |
| count | variadic | 19/85 | +8.042% | +4.863% | +2.555% | -1.041% |
| depth | nested | 0/87 | +6.400% | +3.147% | +2.744% | +0.063% |
| depth | outer | 21/87 | +8.106% | +4.208% | +2.853% | -0.100% |
| depth | variadic | 21/87 | +8.074% | +4.062% | +2.807% | -0.141% |

[Counter samples, output comparisons, tests and measurement scripts](normal-range-counts-and-depths.tar.xz)

## Where macro invocations collect their arguments

The first-range compiler used an instrumented build to count entries to the borrowed slice, general range collector, nested and direct file collectors, and the token collector. Exit status, stdout and stderr matched the uninstrumented binary in all 771 commands. Every file in a row had the counts shown. In the nested depth cases an object-like macro expands to the name of a function-like macro. The range scan saw the end of the object-like expansion buffer. The next read popped the exhausted buffer, then the token collector consumed the invocation from the file one token at a time. Each ordinary outer and variadic depth command entered the general range collector successfully 40 times.

| Dimension | Input | Files | Successful general scans per file | Failed general scans per file | Entries to the file token collector per file |
| --- | --- | ---: | ---: | ---: | ---: |
| depth | outer | 87 | 40 | 0 | 0 |
| depth | nested | 87 | 0 | 40 | 40 |
| depth | variadic | 87 | 40 | 0 | 0 |
| count | used | 85 | 10 | 10 | 10 |
| count | stringized | 85 | 10 | 10 | 10 |
| count | pasted | 85 | 10 | 10 | 10 |
| count | variadic | 85 | 10 | 10 | 10 |
| count | invalid | 85 | 20 | 20 | 20 |
| count | missing | 85 | 0 | 2 | 4 |

[Counter samples, output comparisons, tests and measurement scripts](file-and-buffer-collector-census.tar.xz)

## Source order of diagnostics in file-backed macro arguments

On main at c1d531dc1 the bulk file collector reported raw-token errors for the entire argument before checking its poisoned identifiers. A poisoned identifier followed by an invalid universal character name therefore produced the later diagnostic first. Clang and the existing token collector for an alias agreed on source order. The correction emits earlier poisoned identifiers before each sparse raw-error token, checks raw errors on that token first and checks the remaining identifiers once.

The C17 and C23 matrix covers direct calls and aliases, six kinds of tokens in both argument positions, and seven distances from zero to 128 tokens. All 1,008 results matched Clang’s diagnostic order, source locations and exit status. The patch corrected 84 direct-call streams and preserved all 1,008 preprocessed outputs. The preprocessor suite passed with 4,800 child oracle calls. Independently, the experimental alias collector formerly reversed 20 of 162 diagnostic orderings. All 162 now match the existing token collector.

[Counter samples, output comparisons, tests and measurement scripts](source-order-macro-diagnostics.tar.xz)

## Collecting file arguments after an exhausted macro alias

An object-like macro can expand to a function-like macro name whose arguments are still in the source file. Once the invocation is allocated and its expansion history is captured, the candidate removes exhausted expansion contexts and uses the file range containing the opening parenthesis. The ordered diagnostic fix is included.

The instrumented compiler reproduced all 771 exit statuses, outputs and diagnostics. At each of the 87 nesting depths, all 40 invocations reached the general range collector and none entered the per-token collector. Missing closing delimiters continued through the original error handling. All 162 diagnostic-order cases agreed with the existing compiler. A separate native Release build processed 34 Lua files, SQLite and 1,336 musl files with identical output and diagnostics and passed the Clang-backed preprocessor suite. The table gives calls per file.

| Dimension | Shape | Files | Earlier successes | Earlier token entries | Revised successes | Revised token entries |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| depth | outer | 87 | 40 | 0 | 40 | 0 |
| depth | nested | 87 | 0 | 40 | 40 | 0 |
| depth | variadic | 87 | 40 | 0 | 40 | 0 |
| count | used | 85 | 10 | 10 | 20 | 0 |
| count | stringized | 85 | 10 | 10 | 20 | 0 |
| count | pasted | 85 | 10 | 10 | 20 | 0 |
| count | variadic | 85 | 10 | 10 | 20 | 0 |
| count | invalid | 85 | 20 | 20 | 40 | 0 |
| count | missing | 85 | 0 | 4 | 0 | 4 |

[Counter samples, output comparisons, tests and measurement scripts](ordered-alias-collector-census.tar.xz)

## Whole-project preprocessing with ordered argument diagnostics

The native Release compiler for PR #3732 passed all 1,008 Clang comparisons, with 84 corrected diagnostic streams and unchanged preprocessed output. The native preprocessor suite ran 4,800 child oracles, including all 24 raw-error fixtures. The fix and a separate compiler that also collects file-backed macro aliases each reproduced main’s output and diagnostics on 34 Lua files, SQLite and 1,336 musl files.

Each table cell gives the median paired change in user cycles over five rounds of four complete processes per binary label on the exclusive 9700X. Each build ran under two labels. A pair’s ratio divides the sum of the two candidate medians by the sum of the two reference medians.

| Compiler | Lua | SQLite | musl |
| --- | ---: | ---: | ---: |
| Diagnostic order | +0.193% | +0.572% | +0.193% |
| Diagnostic order and file-backed aliases | -0.641% | -1.012% | -0.045% |


[Counter samples, output comparisons, tests and measurement scripts](native-ordered-diagnostics-and-aliases.tar.xz)

## File token runs across macro argument boundaries

A separate set of 47 widths exercises function-like macro arguments that start in an expansion buffer, continue after a directive, contain nested delimiters and comments, or have no closing delimiter. Each was checked in the default, -C and -CC modes. The table shows invocations of the buffer/file token collector per command before changing the collector.

| Input | Default | -C | -CC |
| --- | ---: | ---: | ---: |
| whole | 0/0 | 0/1 | 0/0 |
| buffer | 1/1 | 1/1 | 1/1 |
| directive | 0/2, 0/3 | 0/2, 0/3 | 0/2, 0/3 |
| nested | 1/1 | 1/1 | 1/1 |
| commas | 0/0 | 0/1 | 0/0 |
| missing | 2/4 | 2/4 | 2/4 |

The candidate classifies file token kinds in 64-token packets and copies ordinary spans through the existing token and origin writer. It handles the delimiters and comment events in order and processes an exhausted argument stack at the same token. All 846 output streams, diagnostic streams and statuses matched the previous file-range compiler. Clang agreed on success or failure for every case and on preprocessing token spellings for the 705 successful inputs. Another 450 combinations covered poisoned names, malformed raw tokens, comments, C17, C23 and directive boundaries. The full Release preprocessor suite passed with 4,800 Clang child calls. Complete native timings are separate.

[Counter samples, output comparisons, tests and measurement scripts](interrupted-file-argument-spans.tar.xz)

## Preserving ordinary argument collection order

Commit `a75adf7b10` limits the argument-specific poison lookup to the exceptional raw-error reader. It preserves all 1,008 Clang comparisons, including the 84 corrected diagnostics, passes the 4,800-oracle preprocessor suite, and reproduces all output and diagnostics for 1,371 project files. Five paired rounds of four complete preprocessing processes each compared the revised compiler, the preceding PR revision, and main. Both main and the revised compiler ran under two labels.

| Project | Revised wall | Revised user cycles | Preceding PR wall | Preceding PR user cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua | -0.787% | -0.077% | -0.194% | -0.031% |
| SQLite | +0.192% | -0.005% | +0.660% | -0.169% |
| musl | -0.211% | -0.040% | -0.173% | -0.403% |

[Counter samples, output comparisons, tests and measurement scripts](cold-raw-argument-diagnostics.tar.xz)

## Complete preprocessing at every measured alias count and depth

The ordered alias collector matched the default compiler’s exit status, standard output and diagnostics on 771 sources. Clang agreed on every successful token stream and all 170 rejections. The native compiler met or beat main in 557 of the 601 complete preprocessing commands. All 340 argument-count cases and all 87 nested alias depths passed. Each row used three rounds and four fresh processes under two labels per build.

| Dimension | Shape | Within main | Median cycle ratio | Worst ratio |
| --- | --- | ---: | ---: | ---: |
| count | pasted | 85/85 | 0.95010 | 0.99394 |
| count | stringized | 85/85 | 0.94916 | 0.98901 |
| count | used | 85/85 | 0.93134 | 0.99429 |
| count | variadic | 85/85 | 0.93003 | 0.98097 |
| depth | nested | 87/87 | 0.77043 | 0.90207 |
| depth | outer | 63/87 | 0.99366 | 1.02305 |
| depth | variadic | 67/87 | 0.99489 | 1.00954 |


[Counter samples, output comparisons, tests and measurement scripts](file-backed-alias-complete-widths.tar.xz)

## Complete preprocessing with interrupted file token runs

The interrupted-file collector matched both preceding compilers on all 846 combinations of invocation, size and comment mode. Clang confirmed all 705 accepted token sequences in the local token dump. Five successful invocation shapes were measured at 47 widths and in all three comment modes. A cell gives the median of three paired ratios using three complete processes per build in each round.

| Invocation | Comments | Sizes | Within main | Median vs main | Worst vs main | Within ordered aliases | Median vs aliases | Worst vs aliases |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| buffer | all | 47 | 46 | 0.98242 | 1.00138 | 44 | 0.98314 | 1.01256 |
| buffer | default | 47 | 39 | 0.99085 | 1.01037 | 46 | 0.98449 | 1.00438 |
| buffer | keep | 47 | 40 | 0.98529 | 1.00718 | 41 | 0.98387 | 1.01090 |
| commas | all | 47 | 42 | 0.98734 | 1.00747 | 37 | 0.99234 | 1.01956 |
| commas | default | 47 | 29 | 0.99809 | 1.02358 | 33 | 0.99531 | 1.00993 |
| commas | keep | 47 | 43 | 0.97970 | 1.00695 | 44 | 0.97668 | 1.00589 |
| directive | all | 47 | 46 | 0.98059 | 1.00723 | 43 | 0.98734 | 1.01976 |
| directive | default | 47 | 36 | 0.98910 | 1.01805 | 44 | 0.98252 | 1.01607 |
| directive | keep | 47 | 40 | 0.98932 | 1.01984 | 44 | 0.98424 | 1.00784 |
| nested | all | 47 | 44 | 0.98996 | 1.00757 | 42 | 0.98657 | 1.02958 |
| nested | default | 47 | 34 | 0.99364 | 1.01435 | 43 | 0.98610 | 1.00291 |
| nested | keep | 47 | 38 | 0.98613 | 1.01614 | 43 | 0.98249 | 1.02450 |
| whole | all | 47 | 37 | 0.98711 | 1.00954 | 35 | 0.99215 | 1.01612 |
| whole | default | 47 | 27 | 0.99893 | 1.02737 | 34 | 0.99344 | 1.01611 |
| whole | keep | 47 | 40 | 0.98713 | 1.00715 | 40 | 0.98165 | 1.01614 |

Across all sizes, 581/705 met main and 613/705 met the preceding alias collector.

[Counter samples, output comparisons, tests and measurement scripts](interrupted-file-argument-sizes.tar.xz)

## Separators in packets with ordered parentheses

When every opening parenthesis precedes every closer, a single ranked closer locates the first return to the outer argument list. Two vector implementations applied this rule to the initial packet or every packet. Each passed three 15,000-case protected sweeps of the complete records. The historical fixed collector supports a subset of the measured inputs.

| Candidate | Reference | Sizes at parity | Median cycle ratio | Worst ratio |
| --- | --- | ---: | ---: | ---: |
| First packet | Historical fixed collector | 796/796 | 0.50091 | 0.79707 |
| First packet | Wide collector | 1044/1044 | 0.56626 | 0.91292 |
| First packet | Preceding range collector | 797/1044 | 0.99562 | 1.05072 |
| All packets | Historical fixed collector | 796/796 | 0.50810 | 0.79932 |
| All packets | Wide collector | 1044/1044 | 0.56747 | 0.91638 |
| All packets | Preceding range collector | 533/1044 | 1.00000 | 1.09305 |


[Counter samples, output comparisons, tests and measurement scripts](ranked-ordered-parenthesis-packets.tar.xz)

## Ordered parenthesis ranks in complete preprocessing commands

The preprocessor combines monotone parenthesis ranks in the first token packet with the existing range and alias collectors. All 1,371 files from Lua, SQLite and musl matched the output and diagnostic streams from main. The complete native Clang-backed preprocessor suite executed 4,800 oracle commands. Five paired rounds of four processes compared two separately placed copies per compiler.

| Project | Wall time | User cycles |
| --- | ---: | ---: |
| Lua | -0.715% | -0.515% |
| SQLite | -1.939% | -0.801% |
| musl | +0.003% | +0.023% |

The musl user-cycle median was above parity. The complete invocation-depth and argument-count gate is measured separately.

[Counter samples, output comparisons, tests and measurement scripts](ranked-initial-packet-complete-projects.tar.xz)

## Retained comments in file-backed macro argument lists

The file argument collector classifies up to 64 token kinds, checks the spelling of possible comment tokens and copies the remaining spans. Recording the number of deleted comments before each separator preserves argument ranges. Raw-error, poison, interrupted and storage-limited calls retain their existing diagnostic order. The trace counts calls that reached the new file collector in the three real projects with -C.

| Project | Argument lists without a dropped comment | Lists with a dropped comment | Tokens visited | Comments dropped |
| --- | ---: | ---: | ---: | ---: |
| lua | 7595 | 1 | 39473 | 2 |
| sqlite | 12215 | 9 | 72905 | 36 |
| musl | 9475 | 0 | 56971 | 0 |

All nine project/option combinations produced identical preprocessing streams and status. The 1,068 fixtures covered 89 widths in four shapes under ordinary preprocessing, -C and -CC. The candidate and its exact PR parent agreed on output, diagnostics and status for every case. Clang agreed on tokens for accepted cases and rejected all 88 invalid comment pastes. These fixtures also passed on the 9700X alongside 4,800 Clang oracle children. The separate 1,008 source-order comparisons and 162 exceptional diagnostic pairs passed.

[Counter samples, output comparisons, tests and measurement scripts](comment-modes-and-real-file-arguments.tar.xz)

## Exposing file-backed alias arguments after history capture

The alias-only change exposes the file containing an opening parenthesis after an exhausted macro expansion. It preserves the opening context until invocation allocation and expansion-history capture are complete. Across 771 boundary commands, 162 exceptional diagnostic pairs and 1,008 Clang source-order cases, the output and diagnostics agree with the diagnostic-order PR. Lua, SQLite and musl produced identical preprocessing output on all 1,371 sources.

| Project | Wall against main | Cycles against main | Wall against PR #3732 | Cycles against PR #3732 |
| --- | ---: | ---: | ---: | ---: |
| Lua | +1.120% | +0.309% | -2.036% | +0.158% |
| SQLite | -0.653% | +0.127% | +0.443% | +0.067% |
| musl | -0.026% | +0.263% | +0.009% | -0.018% |

The alias implementation took more user cycles than main on all three projects in these five paired rounds. Two executable labels per compiler ran four processes per round.

[Counter samples, output comparisons, tests and measurement scripts](isolated-alias-file-collector.tar.xz)

## Argument-stack capacity and history when file calls drop comments

The earlier file collector retained the commas separating macro arguments under `-C`. With a 23-token argument stack, `ALL(EX(1,2,3),X,Y,Z,W,T,Q,H)` then failed during nested expansion. The existing token reader produced `2 1 3 X Y Z W T Q H`. A second correction retains the original invocation-close operation for expansion history. The new collector drops each argument separator, preserves commas belonging to a variadic argument and maps each raw range to the tokens actually stored.

Across 7,272 commands with nine nesting and comment shapes, 14 expansion widths and stack capacities from zero to 192, the corrected reader matched the existing reader on exit status, stdout and stderr. All 880 differences with the previous candidate were false rejections. The in-process regression exercises capacities 17, 18, 23 and 32. It passed on the exact PR parent and corrected compiler and failed on the previous candidate. No environment-variable instrumentation is required by that test.

All 1,068 comment-mode cases, 162 exceptional diagnostic pairs and 1,008 Clang comparisons passed. The complete local Clang-backed preprocessor suite executed 4,800 oracle children. All nine project and comment-mode runs produced the same exit status, preprocessing bytes and diagnostics as PR #3732.

| Project | Sources | Ordinary output bytes | Output bytes with -C | Output bytes with -CC |
| --- | ---: | ---: | ---: | ---: |
| lua | 34 | 2,670,315 | 9,948,555 | 9,991,920 |
| sqlite | 1 | 2,607,361 | 5,901,907 | 6,237,619 |
| musl | 1336 | 23,690,562 | 25,054,338 | 25,056,865 |


[Counter samples, output comparisons, tests and measurement scripts](retained-comment-storage-limits.tar.xz)

## Retained argument columns with eager expansion history

Two collectors use the retained-token mask to write the four argument columns. One compacts complete stores in place. The other compresses each value and source location directly to its destination. Both produced identical diagnostics and output to PR #3736 in 1,068 command-line cases and all nine project/comment-mode combinations across 1,371 translation units. Each integrated Release executable passed the Clang-backed preprocessor suite with 4,800 oracle children.

The direct writer also ran against the original token reader in the same instrumented executable. With eager expansion history enabled, 1,813 of 3,060 origin-capacity probes produced the expected allocation failure and 1,247 succeeded. With the argument stack independently limited, 3,627 of 7,272 commands succeeded and 3,645 failed. Status and both output streams matched on every command. Each of three seeds checked 3,520 protected token arrays, including the retained token kinds, spacing, values, locations, origin writes, separator positions and final count. These checks cover zero-length through 2,049-token ranges and both history settings.

[Counter samples, output comparisons, tests and measurement scripts](compacted-argument-columns-and-origins.tar.xz)

## Native cycles for retained argument tokens and expansion origins

These measurements call the live argument spelling writer in the preprocessor translation unit. They include writes to token kinds, spacing, values, locations, separator positions and expansion origins. The inputs end at a protected page. Each row covers 220 lengths from zero through 2,049 tokens with history enabled and disabled. Each cell compares seven interleaved passes across three native seeds with the exact writer in #3736.

| Argument shape | In-place compaction at parity | Median ratio | Maximum | Direct column writes at parity | Median ratio | Maximum |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| All tokens retained | 431/440 | 0.7518 | 1.0500 | 435/440 | 0.7478 | 1.0222 |
| Separators only | 348/440 | 0.4922 | 1.3889 | 356/440 | 0.3890 | 1.0770 |
| All comments | 431/440 | 0.9345 | 1.0235 | 430/440 | 0.9016 | 1.0155 |
| Comment every third token | 440/440 | 0.1264 | 0.8734 | 440/440 | 0.1161 | 0.8625 |
| Commas and comment runs | 387/440 | 0.3043 | 1.0991 | 356/440 | 0.2577 | 1.0987 |
| Single final comment | 388/440 | 0.8047 | 2.1102 | 410/440 | 0.7987 | 1.4068 |
| Commas, comments and other unknowns | 388/440 | 0.2388 | 1.0996 | 354/440 | 0.2116 | 1.0958 |
| Comments at packet ends | 265/440 | 0.7972 | 2.2639 | 326/440 | 0.7755 | 1.4709 |

Each alternative passed the independent protected-state oracle in all 3,520 cases per seed. Both improved the median in every input shape. Each also lost at some short or sparse input sizes. The complete file-backed invocation and the project preprocessing measurements use a separate harness.

[Counter samples, output comparisons, tests and measurement scripts](retained-argument-spelling-cycles.tar.xz)

## Full-project preprocessing with the submitted comment-mode collector

At submitted head `2593861ccd9ea20cdc04be7820c79952f162de1c`, the complete preprocessor reproduced its parent’s output and diagnostics for all 1,371 project inputs in the three comment modes. Each result compares two aliases of each executable, four processes per alias and five locked rounds.

| Workload | Elapsed time | User cycles | Unchanged baseline alias, cycles | Unchanged candidate alias, cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua default | +0.809% | +0.078% | +0.167% | +0.414% |
| Lua -C | +0.415% | +0.654% | -0.006% | +0.172% |
| Lua -CC | +0.558% | +0.580% | -0.033% | -0.102% |
| SQLite default | -0.492% | +0.244% | +0.039% | -0.067% |
| SQLite -C | -0.667% | -0.733% | -0.342% | -0.069% |
| SQLite -CC | +2.331% | +0.377% | +0.408% | +0.179% |
| musl default | -0.490% | -0.467% | -0.143% | +0.015% |
| musl -C | +0.500% | +1.034% | -0.003% | -0.121% |
| musl -CC | +0.296% | +1.238% | +0.002% | -0.185% |

[Counter samples, output comparisons, tests and measurement scripts](submitted-comment-mode-project-clocks.tar.xz)

## Complete preprocessing at every measured argument width

The submitted collector at `2593861ccd9ea20cdc04be7820c79952f162de1c` and its diagnostic-order parent ran as complete preprocessors on 89 widths from 0 through 1,025 in four input shapes. Both programs produced identical status and output for all 1,068 inputs and modes. The 88 dense cases already rejected under `-CC` were excluded from timing. Each of the other 980 cases ran with two aliases per executable, five process runs per alias and three independently locked rounds. The table counts cases where the median paired change met or beat the parent.

| Mode | Elapsed | User cycles | Both | Largest cycle increase |
| --- | ---: | ---: | ---: | ---: |
| Default | 254/356 | 50/356 | 46/356 | +1.622% (nested, width 43) |
| `-C` | 248/356 | 118/356 | 103/356 | +2.565% (location, width 46) |
| `-CC` | 163/268 | 34/268 | 25/268 | +3.228% (location, width 54) |

[Counter samples, output comparisons, tests and measurement scripts](all-comment-mode-widths.tar.xz)
