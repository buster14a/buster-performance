# Foreign DWARF relocation batches (#3453)

## Missing symbols and real partial relocation batches

The ordinary Clang-built Lua, SQLite and musl input set contained 106,828 DWARF relocations in 91 sections. Of those sections, 85 ended with a partial batch, accounting for 204 records. A GCC-built input set contained 50,949 relocations in 139 sections, with 437 records in 128 partial batches. All 82 objects had symbol tables. The complete foreign reader rejected three altered symbol tables before the debug relocation loop. These checks cover the ELF section types and DWARF section names the linker retains.

With no symbols, index zero is also out of bounds. A nonempty relocation section therefore reports its first relocation. An unsupported relocation type takes priority over a missing symbol. Empty sections succeed. Each of three protected 9700X sweeps covered 55,872 inputs through 131,073 relocations and all 64 byte placements. A separate timing sweep used nine type cases at 97 section sizes for each of three seeds. The table reports the paired median across seeds, summarized over all 873 cells. The complete-link and ordinary partial-batch comparisons are separate.

| Implementation | Reference | At parity or faster | Median cycle ratio | Largest cycle ratio |
| --- | --- | ---: | ---: | ---: |
| Tail diagnostic | Default | 873/873 | 0.34699 | 0.95200 |
| Tail diagnostic | Exact | 873/873 | 0.46129 | 0.88148 |
| Packet type comparison | Default | 873/873 | 0.36341 | 0.95200 |
| Packet type comparison | Exact | 873/873 | 0.48544 | 0.87879 |
| Check before batches | Default | 873/873 | 0.29197 | 0.91200 |
| Check before batches | Exact | 873/873 | 0.38835 | 0.84328 |

[Counter samples, output comparisons, tests and measurement scripts](native-missing-symbols.tar.xz)

## Qualifying the first relocation diagnostic against both readers

The selected implementation handles an empty relocation section first. Otherwise an object with zero symbols can use the first relocation alone to report its error. The historical exact reader checks the relocation type before the symbol index. An unknown type wins even when the index is zero.

The native 9700X comparison covered 97 sizes and nine type cases at each size for three seeds, with 55,872 guarded correctness comparisons per seed. The direct first-record implementation beat both references at every size and type, including sections of 131,073 records. Four representative ratios are shown below. The independent local Release compiler passed its foreign-link and GCC/ld.lld corpus suites. The complete executables, linker streams, and program exit output for Lua, SQLite and musl matched main at one and eight lanes.

| Reference | Cases at parity or faster | Median cycle ratio | Largest cycle ratio |
| --- | ---: | ---: | ---: |
| main | 873/873 | 0.28293 | 0.91935 |
| exact | 873/873 | 0.37540 | 0.92857 |

[Counter samples, output comparisons, tests and measurement scripts](zero-symbol-order-qualification.tar.xz)

## One-lane and eight-lane links on eight physical cores

Both candidate compilers and their common Release parent reproduced the six linked executables byte for byte, including both linker streams and the programs’ output. The measurements used CPUs 0 through 7 on eight physical cores of the 9700X. Each build ran under two aliases, in five paired rounds of four complete processes per label. Each cell gives the median of the within-round ratios, with both aliases averaged before comparing builds.

| Program | ELF order wall time | ELF order user cycles | DWARF first error wall time | DWARF first error user cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua (1 lane) | +1.827% | -0.570% | -1.495% | -0.153% |
| SQLite (1 lane) | +0.210% | -0.513% | -2.041% | +0.076% |
| musl (1 lane) | -0.648% | -0.783% | -2.882% | -0.663% |
| Lua (8 lanes) | -0.474% | +0.128% | +0.608% | +3.216% |
| SQLite (8 lanes) | +3.660% | +0.488% | +11.125% | +0.939% |
| musl (8 lanes) | -3.018% | +0.575% | +10.724% | +2.200% |

The DWARF change increased eight-lane SQLite and musl wall time by 11.125% and 10.724%. Its zero-symbol kernel passed all 873 native comparisons. The external objects used for linking contain debug relocations with nonempty symbol tables. The whole-link experiment includes threads, loading and executable writing. It measures their combined cost.

[Counter samples, output comparisons, tests and measurement scripts](eight-core-complete-link-processes.tar.xz)

## Address fields in linked projects and independent eight-lane results

The instrumented linker counted the full eight-relocation packets whose lanes were all either recorded ABS64 symbol addresses or section-relative ABS32 values. For every project the same count was obtained at one and eight lanes. Each linked executable, both linker streams and both program streams matched main. No input debug section had an empty symbol table.

| Program | Debug relocation sections | Relocations | Full packets | Matching full packets | Tail relocations |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 70 | 29157 | 3625 | 3625 | 157 |
| sqlite | 4 | 77449 | 9680 | 9680 | 9 |
| musl | 17 | 222 | 23 | 23 | 38 |

An independent eight-lane run pinned complete links to eight physical cores. The two patches were timed separately against main, using two labels per compiler in five rounds of four processes each. The DWARF fix passed 10,517 foreign-command checks, 1,189 DWARF checks and 110 external corpus checks.

| Project | DWARF wall | DWARF cycles | ELF order wall | ELF order cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua | +1.163% | +0.252% | +0.893% | -1.057% |
| SQLite | +3.012% | +0.685% | +2.752% | -0.279% |
| musl | +25.783% | +2.731% | -0.485% | +1.087% |

[Counter samples, output comparisons, tests and measurement scripts](observed-address-fields-and-eight-core-links.tar.xz)

## Address-field packets on protected relocations and complete links

Specializing relocation packets for records with an absolute 64-bit symbol address and patches with a section-relative 32-bit address reproduced all 18 linked programs and their 72 command and program streams. The full linker passed 10,517 foreign-command checks, 1,189 DWARF checks and 110 external corpus checks. Three independent sweeps each compared 6,740 protected relocation layouts and 55,872 zero-symbol cases.

| Packet shape | Sizes at parity against main | Median cycle ratio |
| --- | ---: | ---: |
| Section-relative 32-bit | 78/78 | 0.8914 |
| Recorded 64-bit | 78/78 | 0.8888 |
| One-third recorded | 77/78 | 0.9412 |
| Variable split | 78/78 | 0.9301 |

| Empty symbol table comparison | Sizes at parity | Median cycle ratio |
| --- | ---: | ---: |
| Historical exact reader | 873/873 | 0.3871 |
| Main | 873/873 | 0.2906 |
| Zero-symbol PR | 0/873 | 1.0252 |

Complete links on one and eight physical cores used five paired rounds of four commands per label. The implementation increased eight-core elapsed time for Lua and SQLite.

| Project and lanes | Address-field wall | Address-field user cycles | Previous PR wall | Previous PR user cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua 1 | -5.500% | -0.538% | -5.368% | -0.407% |
| SQLite 1 | -2.250% | +0.205% | -1.924% | -0.404% |
| musl 1 | -2.721% | -0.656% | -1.250% | -0.380% |
| Lua 8 | +6.613% | +2.788% | +4.662% | -0.451% |
| SQLite 8 | +14.217% | +0.379% | +10.706% | +0.605% |
| musl 8 | -1.815% | +2.387% | -12.740% | +3.731% |

[Counter samples, output comparisons, tests and measurement scripts](address-field-packets-and-complete-links.tar.xz)

## Reusing the section header for relocation failures

An ELF relocation section without symbols must diagnose its first relocation without accessing the symbol table or an output column. The relocated section header has already supplied the file offset required by this diagnostic. Three versions reuse that offset at different points in the reader. All versions returned identical diagnostics and output on 55,872 protected empty-symbol cases per seed and 7,600 general cases per seed.

| Header-offset calculation | Comparator | Sizes at parity | Median cycle ratio | Maximum ratio |
| --- | --- | ---: | ---: | ---: |
| Before symbol resolution | Historical scalar | 873/873 | 0.3746 | 0.8414 |
| Before symbol resolution | Main | 873/873 | 0.2819 | 1.0000 |
| After header checks | Historical scalar | 873/873 | 0.4423 | 0.9091 |
| After header checks | Main | 864/873 | 0.3350 | 1.0811 |
| Out-of-line failure | Historical scalar | 873/873 | 0.8914 | 0.9850 |
| Out-of-line failure | Main | 864/873 | 0.6675 | 1.0360 |

A separate valid-packet experiment checked each patch width against the following relocation’s offset. The table covers guarded full packets with eight or more relocations. Each ratio uses three paired seeds. The mixed-width case still has lengths above parity.

| Successor bounds against main | Sizes at parity | Median cycle ratio | Maximum ratio |
| --- | ---: | ---: | ---: |
| 32-bit section-relative patches | 78/78 | 0.8977 | 0.9806 |
| 64-bit recorded addresses | 78/78 | 0.8988 | 0.9770 |
| Mixed widths in each packet | 73/78 | 0.9620 | 1.0352 |
| Varying number of recorded addresses | 78/78 | 0.9387 | 0.9758 |


[Counter samples, output comparisons, tests and measurement scripts](first-error-offset-and-patch-limits.tar.xz)

## Complete links with the parsed relocation offset

Reusing the parsed relocation-section offset passed 10,517 foreign-driver checks, 1,189 DWARF checks and the corpus cross-check against GCC and ld.lld. Lua, SQLite and musl were each linked with one and eight lanes on physical cores 0–7. All 90 SHA-256 entries matched across the three compilers for each executable, both linker streams and both program streams.

Five rotated rounds compared four complete processes per build label. Each compiler had two labels and the reference was the mean of the two main labels in each round. The table reports median paired changes relative to main. All 873 empty-symbol kernel sizes met scalar. The eight-lane Lua command still exceeded main on both measures.

| Link | Lanes | Parsed offset wall | Cycles | Submitted #3733 wall | Cycles |
| --- | ---: | ---: | ---: | ---: | ---: |
| Lua | 1 | +1.715% | -0.714% | +0.923% | -0.931% |
| SQLite | 1 | -1.019% | -0.434% | -0.783% | -0.492% |
| musl | 1 | -2.596% | -1.425% | -0.702% | -1.088% |
| Lua | 8 | +5.525% | +3.068% | -2.318% | -0.724% |
| SQLite | 8 | +1.051% | -0.407% | +2.030% | -0.148% |
| musl | 8 | -0.654% | -5.489% | +2.290% | -3.868% |


[Counter samples, output comparisons, tests and measurement scripts](parsed-offset-complete-links.tar.xz)

## Complete links with reused relocation entries and conditional stores

The follow-up to #3733 reuses the relocation entry span and offset and skips empty patch and record stores. With all processes allowed the same eight physical cores and the linker set to one or eight lanes, all three compilers produced identical executables, linker streams and program output on all six configurations. The foreign corpus passed all 110 checks.

| Workload | Elapsed time | User cycles | Unchanged baseline alias, cycles | Unchanged candidate alias, cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua, 1 lane | -1.763% | -0.391% | -1.322% | -0.081% |
| SQLite, 1 lane | -0.919% | -0.024% | -1.186% | +0.056% |
| musl, 1 lane | +1.023% | -0.797% | -0.483% | +0.588% |
| Lua, 8 lanes | +3.922% | +3.069% | -0.138% | +7.879% |
| SQLite, 8 lanes | +2.052% | +0.438% | +0.907% | +0.337% |
| musl, 8 lanes | +3.063% | -3.310% | +1.473% | +2.227% |

The complete eight-lane Lua link took more cycles in every round. The median increase was 3.069%. The change is held on ordinary multicore linking.

[Counter samples, output comparisons, tests and measurement scripts](reused-relocation-spans-complete-links.tar.xz)
