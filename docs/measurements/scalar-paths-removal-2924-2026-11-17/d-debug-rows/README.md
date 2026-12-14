# DWARF line-program groups and tails on the 9700X

Issue #3454 covers the remaining scalar row writer. Native Release baseline `0a2c3034cf6093cda0f461e519ceb04484739259` groups four unmarked rows from the same file. A partial group, a prologue marker or a change of file can reach the scalar encoder. An experimental change encodes one through four rows with bounded loads and stores. It places the prologue marker immediately before the special opcode or copy, after any address and line advances.

Each tier compiled one SQLite, 34 Lua and 1,336 musl translation units with debug information. The census reconstructs the existing row grouping from GNU readelf’s raw line program. The last column counts mid-sequence file changes.

| Tier | Corpus | Functions | Total rows | Scalar rows | Four-row groups | Prologue markers | File changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | lua | 1096 | 12846 | 3750 | 2274 | 1096 | 0 |
| 0 | musl | 2756 | 30273 | 8781 | 5373 | 2756 | 0 |
| 0 | sqlite | 2668 | 56462 | 8730 | 11933 | 2668 | 0 |
| 1 | lua | 639 | 29936 | 2188 | 6937 | 639 | 0 |
| 1 | musl | 1829 | 49592 | 8880 | 10178 | 1829 | 2137 |
| 1 | sqlite | 1388 | 160440 | 4612 | 38957 | 1388 | 0 |

The 9700X experiment times the complete line-program sizing and writing functions over 128 functions, at 36 sizes through 513 rows per function. Every one of the 180 cells produced identical bytes and size, including a 16-byte sentinel. Independently decoding 806 boundary batches and 4,096 mixed batches under ASan and UBSan also passed.

| Input shape | Sizes matching or beating baseline, median of three runs |
| --- | ---: |
| Ordinary special deltas without marks | 1 / 36 |
| One prologue marker per nonempty function | 8 / 36 |
| Marked, with occasional file changes | 22 / 36 |
| Marked, with a file change on every row | 0 / 36 |
| Wide LEB deltas, marked, with occasional file changes | 35 / 36 |

One ordinary row cost 1.505 times the baseline. Wide LEB rows benefited, but common special rows and file boundaries keep the original writer in production. The measurements time the line-program component and do not establish whole-compiler performance.

To reproduce, copy the baseline’s `src/buster/compiler/debug.c` to `base-debug.c`, apply `prototype.patch` and copy the updated file to `head-debug.c`. Extract the harness alongside both files and run `bash mini-run` under the shared exclusive lock with CPU 2 and native Release Clang 23.1.4. The five columns are shape, row count, baseline ticks, candidate ticks and their ratio. The standalone decoder uses `-O2 -march=native -fsanitize=address,undefined -fno-sanitize-recover=all`. [Results, census commands, prototype and fixtures](reproduce.tar.xz)

## Short line programs with file changes inside a packet

Sixteen rows form one packet of special opcodes or short address and line advances. File changes with one-byte operands and the prologue marker are included in the packet. Longer operands retain the four-row vector LEB writer. Each of the 180 fixtures exercised counting and emission for 128 functions, checked every line-program byte against the original, and checked the output boundary. Three pinned 9700X rounds measured both counting and emission.

| Row distribution | At or below original | Median ratio | Largest ratio (rows) |
| --- | ---: | ---: | ---: |
| Unmarked, same file | 26/36 | 0.82313 | 1.55036 (1) |
| Marked, same file | 33/36 | 0.61719 | 1.43841 (1) |
| Marked, occasional file changes | 32/36 | 0.43067 | 1.58954 (1) |
| Marked, every row changes file | 32/36 | 0.26025 | 1.54872 (1) |
| Wide line and offset advances | 34/36 | 0.72045 | 1.18506 (1) |

[Counter samples, output comparisons, tests and measurement scripts](inline-file-changes.tar.xz)

## Function framing and guarded line programs

Both variants write the DWARF function header and end-sequence together with the first or last row packets. The second also omits repeated file-change checks where a packet has one file. In an independent guard-page comparison, all three packet writers matched the parent across 5,400 complete line programs, counting offsets and emitted relocation offsets, including multi-byte operands. Each native input times counting and emission for 128 functions. Cells count widths where the median of three paired counter ratios was at or below the original.

| Variant | Unmarked | Marked, same file | Occasional file changes | Every row changes file | Wide advances |
| --- | ---: | ---: | ---: | ---: | ---: |
| framerows | 21/36 | 31/36 | 30/36 | 32/36 | 33/36 |
| framedeltas | 19/36 | 32/36 | 31/36 | 32/36 | 34/36 |

[Counter samples, output comparisons, tests and measurement scripts](framed-line-programs.tar.xz)

## Eight independent line sequences, empty frames and wide deltas

The writer processes eight independent line sequences in parallel. Their size prefix determines every address relocation and output location. The second version emits a contiguous frame for empty sequences. The third handles one-to-five-byte unsigned PC and signed line operands in each lane. Each implementation passed its independent guarded output and relocation checks (4,800, 6,800 and 8,800 complete line programs, respectively). The 9700X replayed all 36 row counts in five shapes in three paired rounds. The table reports median candidate/parent tick ratios for one-row functions and the count at parity over all 180 cases. Multiple small multirow inputs still exceed parity.

| Writer | Sizes at parity | Simple | Prologue | Occasional file change | Changing file | Wide operands |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Eight short functions | 161/180 | 0.729 | 0.679 | 0.649 | 0.613 | 3.027 |
| Contiguous empty sequences | 166/180 | 0.731 | 0.677 | 0.652 | 0.621 | 2.995 |
| Wide single-row operands | 166/180 | 0.740 | 0.683 | 0.664 | 0.638 | 0.469 |

[Counter samples, output comparisons, tests and measurement scripts](grouped-independent-functions.tar.xz)

## Leading advances and irregular line units

Five line writers passed their protected output, relocation and sizing comparisons. The first workload uses 128 functions per unit at each of 36 row counts and five line shapes. The second varies function count from 1 through 128, row count from 0 through 257 and includes irregular function lengths and wide line deltas. All 819 mixed-unit outputs matched in every seed. Ratios are medians of three paired 9700X measurements.

| 128 functions per unit | Cases at parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| `sizedrows` | 172/180 | 0.48313 | 1.29317 |
| `groupfunctions` | 128/180 | 0.68674 | 2.85170 |
| `secondline` | 175/180 | 0.53480 | 1.20254 |
| `firstadvance` | 177/180 | 0.49276 | 1.07847 |
| `splitadvance` | 178/180 | 0.48870 | 1.05678 |

| Variable function counts | Cases at parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| `firstadvance` | 657/819 | 0.74960 | 1.68762 |
| `splitadvance` | 654/819 | 0.74738 | 1.68762 |

The integrated first-advance compiler also reproduced all 2,742 debug objects and both compiler streams on Lua, SQLite and musl across two tiers. The pinned Release build, baked-table check and debug writer tests passed locally. The local external-consumer run failed its GDB checks and skipped perf. Neither tool is installed in that workspace.

[Counter samples, output comparisons, tests and measurement scripts](wide-and-irregular-line-units.tar.xz)

## Encoding wide row operands two rows at a time

The line writer packs two rows into eight 64-bit fields, with a file change, address advance, line advance and final row opcode in each half. A mask selects the encoded bytes once their operand lengths are known. The last variant also computes size-only packets directly. Each candidate matched 21,600 guarded complete line programs. All three 9700X seeds checked the exact bytes in 819 mixed-function workloads before timing. The remaining size-only variant losses occur at row limits of eight or less.

| Writer | Cases at parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| `unitheader` | 648/819 | 0.75571 | 1.64768 |
| `frameheader` | 652/819 | 0.75218 | 1.65067 |
| `pairfields` | 729/819 | 0.60698 | 1.70270 |
| `paircount` | 735/819 | 0.52591 | 1.64414 |

[Counter samples, output comparisons, tests and measurement scripts](paired-variable-dwarf-fields.tar.xz)

## Partial groups of DWARF functions with no rows

The writer compresses adjacent empty sequences with one- or two-byte address advances, including groups smaller than eight functions. Protected function and relocation arrays confirmed 7,776 count, address and byte comparisons for the inline and out-of-line empty-sequence helper. The count-plus-paired-rows implementation matched 21,600 guarded line programs. The independent complete mixed-program gate still favors the previous paired-row candidate (735/819). For one empty function the extra packet setup approximately doubles the total writer time on the native host.

| Writer | Cases at parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| Empty sequences | 622/819 | 0.78302 | 2.16564 |
| Empty sequences with paired row counts | 708/819 | 0.54684 | 2.10180 |

[Counter samples, output comparisons, tests and measurement scripts](partial-empty-line-sequences.tar.xz)

## Native GDB source breakpoints and sampled call chains

The unchanged compiler and the integrated first-address-advance writer each passed all eight GDB and perf configurations. Single- and two-unit programs preserved the source breakpoint, the three-frame backtrace, sampled DWARF call chains and source lines. The test also compared linked debug sections for the GNU and LLVM linkers. Both complete native commands exited with status zero.

[Counter samples, output comparisons, tests and measurement scripts](native-dwarf-consumers.tar.xz)

## Encoding variable-length operands in complete DWARF function frames

Both writers form the variable-length file number and final address advance from their seven-bit groups. Each matched the independent size, emitted bytes and relocation offsets for 21,600 complete programs at protected ends. In three native sweeps the separate-header writer reached parity on 671 of 819 mixed programs. The joined writer reached 648. The largest losses in this experiment occurred in small groups of empty functions. The earlier paired-row writer remains ahead on this matrix.

| Writer | Cases at parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| Separate header and trailer | 671/819 | 0.60250 | 1.97382 |
| Joined empty-function frame | 648/819 | 0.63602 | 2.15445 |

[Counter samples, output comparisons, tests and measurement scripts](variable-width-function-frames.tar.xz)

## Short DWARF sequences for functions with zero or one line row

Each implementation reproduced the counted length, emitted bytes and relocation offsets in 21,600 independent guarded programs. Native timing ran the count and write together for 819 mixed programs in each of three seeds. The empty-function writer reached 729 cases at parity. Adding the single-row encoding reached 726. The largest measured losses for both were groups of empty functions in the third input shape.

| Writer | At parity | Median / original | Largest ratio | Functions, nominal rows, shape |
| --- | ---: | ---: | ---: | --- |
| Short empty-function sequence | 729/819 | 0.53659 | 1.64970 | 16, 0, 2 |
| Short empty- or single-row function sequence | 726/819 | 0.54420 | 1.71318 | 32, 0, 2 |

[Counter samples, output comparisons, tests and measurement scripts](short-dwarf-function-sequences.tar.xz)
