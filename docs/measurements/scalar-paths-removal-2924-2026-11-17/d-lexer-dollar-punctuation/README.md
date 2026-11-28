# Dollar punctuation in the lexer and preprocessor

The parent is buster14a/buster@cc7d4ffb449c1f57d8d867c2ad2bf6dc6bfebc7f. The original preprocessor scans the existing token range for dollars and re-tokenizes matching contiguous runs when `-fno-dollars-in-identifiers` or assembler-with-cpp makes the dollar sign punctuation. A counter records complete scans and the work in the rare positive cases. The whole-file restart counter records the split routine abandoning a partial result. The final two columns include other scalar callers using the same flag, including those in assembler mode. All twelve preprocessing invocations exited successfully.

| Input | Dialect | Scan calls | Token rows | Positive byte scans | Calls with a run | Bytes in runs | Whole-file restarts | All flagged scalar lexes | Bytes in flagged scalar lexes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua | default | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| lua | nodollars | 3,101 | 1,551,479 | 8 | 0 | 0 | 0 | 0 | 0 |
| lua | asm | 3,053 | 1,412,499 | 8 | 0 | 0 | 0 | 588 | 1,176 |
| sqlite | default | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| sqlite | nodollars | 160 | 1,234,862 | 2 | 1 | 33 | 0 | 6 | 33 |
| sqlite | asm | 156 | 1,230,352 | 2 | 1 | 33 | 0 | 625 | 2,402 |
| musl | default | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| musl | nodollars | 23,153 | 16,498,273 | 203 | 0 | 0 | 0 | 0 | 0 |
| musl | asm | 23,153 | 16,503,617 | 203 | 0 | 0 | 0 | 0 | 0 |
| dense | default | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| dense | nodollars | 2 | 1,804 | 1 | 1 | 49 | 0 | 10 | 49 |
| dense | asm | 2 | 1,808 | 1 | 1 | 49 | 0 | 10 | 49 |

## Complete preprocessing

The candidate passes the dialect to initial tokenization and removes the post-tokenization split. The vector property and kind tables distinguish dollar punctuation, and C++ standard literal-suffix recognition observes the same boundary. The fixture freezes Clang's raw tokens and checks kinds, start-of-line flags and both extents at 65 offsets across a lexer chunk boundary. This fixture rejected four deliberate errors in word classification, output kind, suffix extent and forcing the entire source through scalar tokenization. Three 200,000-input lexer seeds passed. The Clang-backed preprocessor suite passed 419 fixed cases, 240 windowed sources, 24 complete units and 128 generated cases for each of C17 and C23.

Five paired rounds ran three processes per side on CPU 2 of the locked Ryzen 7 9700X. Each cell is the median change in user cycles. Preprocessed output SHA-256 and diagnostics matched separately in every cell. The parent always uses whole-file preparation in the two explicit dollar-punctuation dialects. The candidate also honors windowed preparation in those dialects.

| Dialect | Input | Default window | Whole file | 4 KiB window |
| --- | --- | ---: | ---: | ---: |
| default | lua | +0.284% | +0.185% | +0.116% |
| default | sqlite | +0.032% | +0.200% | +0.466% |
| default | musl | +0.258% | +0.277% | +0.295% |
| nodollars | lua | +0.125% | +0.458% | +4.044% |
| nodollars | sqlite | -34.091% | -32.179% | -27.963% |
| nodollars | musl | -0.008% | +0.289% | +1.109% |
| asm | lua | +0.516% | +0.452% | +4.222% |
| asm | sqlite | -35.398% | -33.048% | -28.954% |
| asm | musl | +0.031% | +0.279% | +1.020% |

## Guarded raw tokenization

The independent matrix places each input against an unreadable page. Ten byte distributions exercise dollars in words, numbers, C and C++ literals, standard suffixes, comments, splices, raw strings and Unicode. The 90 widths cover zero through 65 and boundaries through 65,536 bytes. Correctness runs twelve flag sets and checks kinds, start offsets and end offsets. Each series passed 43,200 comparisons per seed over three seeds. Timings use the no-dollar flag, nine within-seed rounds and the median of three seed-level ratios.

| Vector design | At or below parent dispatcher | At or below forced scalar | Median / forced scalar |
| --- | ---: | ---: | ---: |
| Dynamic dialect flags | 116/900 | 124/900 | 9.102 |
| Dialect lookup tables | 122/900 | 128/900 | 8.834 |
| Dollar presence scan | 118/900 | 126/900 | 8.877 |
| Word and punctuation packets | 225/900 | 220/900 | 6.717 |
| Packets with separated operators | 288/900 | 287/900 | 5.651 |
| Guarded word packets | 232/900 | 224/900 | 6.709 |
| Shared dialect loops | 117/900 | 125/900 | 8.904 |
| Shared loops with dollar presence scan | 125/900 | 129/900 | 8.908 |
| Property vectors selected at entry | 122/900 | 129/900 | 8.978 |

The complete compiler improves substantially on SQLite in the explicit dialects, but several Lua and musl comparisons and many raw input sizes remain slower. The deletion is under qualification.

[Sources, commands, reach counters, frozen oracles, protected inputs and native process logs](dollar-punctuation-native.tar.xz)

## Sharing the dialect loops

Both dollar modes share the same vector loop. The lexer first checks whether the remaining source contains a dollar byte. All 27 preprocessor output digests and diagnostic streams matched the parent. Each cell reports the median change in user cycles over five pairs of three processes per side. 8 of the 27 measurements met the parent. Three lexer seeds and the Clang preprocessor suite passed.

| Dialect | Input | Default window | Whole file | 4 KiB window |
| --- | --- | ---: | ---: | ---: |
| default | lua | +0.028% | +0.081% | +0.135% |
| default | sqlite | -0.188% | +0.012% | +0.408% |
| default | musl | +1.066% | +0.964% | +0.918% |
| nodollars | lua | +0.091% | -0.154% | +3.295% |
| nodollars | sqlite | -33.961% | -32.501% | -28.142% |
| nodollars | musl | +0.673% | +0.785% | +1.785% |
| asm | lua | +0.013% | +0.227% | +3.848% |
| asm | sqlite | -35.073% | -32.938% | -28.832% |
| asm | musl | +0.847% | +0.377% | +1.634% |

[Candidate, native comparisons and test outputs](common-preprocessing.tar.xz)

## Selecting dollar punctuation once per file

The preprocessor checks for a dollar byte once at file preparation and passes that choice into every tokenization window. All 27 preprocessor output digests and diagnostic streams matched the parent. Each cell reports the median change in user cycles over five pairs of three processes per side. 15 of the 27 measurements met the parent. Three lexer seeds and the Clang preprocessor suite passed.

| Dialect | Input | Default window | Whole file | 4 KiB window |
| --- | --- | ---: | ---: | ---: |
| default | lua | +0.437% | +0.875% | +0.355% |
| default | sqlite | -0.064% | -0.140% | -0.225% |
| default | musl | -0.002% | +0.051% | -0.098% |
| nodollars | lua | +0.746% | +0.736% | +4.468% |
| nodollars | sqlite | -34.614% | -32.073% | -28.167% |
| nodollars | musl | -0.226% | -0.301% | +1.025% |
| asm | lua | +0.865% | +1.083% | +4.369% |
| asm | sqlite | -34.444% | -32.593% | -28.206% |
| asm | musl | -0.222% | -0.100% | +0.801% |

[Candidate, native comparisons and test outputs](once-preprocessing.tar.xz)
