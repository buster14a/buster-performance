# Preceding newlines across 128-byte token windows

The preprocessor’s refinement pass tests the byte before each token start for CR or LF. The candidate at `0be909471` keeps the compact byte permutation, packs two distant bytes for a two-token group and gathers dwords for three to sixteen distant tokens. This removes the scalar loop on spans greater than 128 bytes. Base is `6ac6c1d5a`. [Compiler issue #3440](https://github.com/buster14a/buster/issues/3440)

## Isolated gate

Nine interleaved rounds ran on CPU 2 of the Ryzen 7 9700X under its exclusive lock, with Clang 23.1.4, `-O3 -march=znver5`. Each call used between one and sixteen starts. The matrix covers seven strides (5, 64, 127, 128, 129, 165 and 4097) and three placements (interior, near the beginning, ending at the input boundary). Both kernels agree with an independently computed mask before timing. Each table entry divides median candidate cycles by median base cycles for an individual cell, then reports the range. [Raw samples](samples.tsv) · [Harness](gate.c) · [Replay script](replay.sh)

| Starts | Cells | Range |
| --- | ---: | ---: |
| 1 | 21 | 0.468–0.957 |
| 2 | 21 | 0.460–0.946 |
| 3–4 | 42 | 0.460–0.953 |
| 5–8 | 84 | 0.432–0.957 |
| 9–16 | 168 | 0.366–0.949 |

An independent replay extracted both kernels from the published Git revisions. All 336 cells passed again, including every wide-span size. [Replay samples](replay-samples.tsv)

The base census reached wide spans in 1,170 of 5,521 SQLite calls, 5,675 of 24,454 Lua calls and 1,017 of 129,078 musl calls. Every wide call had sixteen active starts. The integrated refinement suite passed 560 guarded lookup cases, 20,000 random inputs, 50,570 spellings, 9,600 existing page-edge inputs and 1,171 source files. Guarded fixtures cover both ends of the buffer, 32-bit signed index boundaries and differences in inactive lanes.

## Complete preprocessing

Both executables produced identical stdout and stderr for SQLite, all 34 Lua units and all 1,336 musl units. The table gives each of three rounds’ changes in median user cycles. The control ran the base executable a second time. The first comparison used three runs per executable. Each placement round used six frontend unit offsets (0, 704, 1408, 2112, 2816 and 3520), three fresh executable copies at each offset, and two runs per copy. [Raw driver results, controls and output digests](driver-logs.tar.gz)

| Corpus | Single layout | Single control | Six layouts | Six-layout control |
| --- | --- | --- | --- | --- |
| SQLite | +0.92%, +0.01%, +0.64% | +0.50%, −0.27%, +0.44% | +0.65%, +1.35%, +0.42% | +0.80%, −0.30%, +0.23% |
| Lua | +0.91%, +1.13%, +0.66% | +0.27%, +0.43%, +0.21% | +0.30%, +0.35%, +0.01% | −0.08%, +0.10%, +0.01% |
| musl | −0.01%, +0.42%, +0.23% | +0.01%, −0.14%, +0.46% | −0.11%, +0.01%, −0.14% | −0.02%, −0.12%, −0.02% |

The isolated gate passed all 336 cells. SQLite took more cycles in each placement round, and Lua took more in each original round. The whole-driver gate stays open for this revision.

## Same-binary and standalone follow-ups

The same-binary experiment put the baseline, inline candidate and out-of-line candidate in one compiler. Seven rounds per corpus alternated the order of all three and a second selection of the baseline. The table compares median user cycles on CPU 2 under the exclusive lock.

| Corpus | Baseline control | Inline candidate | Out-of-line candidate |
| --- | ---: | ---: | ---: |
| lua | +0.11% | +0.02% | +0.13% |
| sqlite | +0.68% | +0.06% | +1.20% |
| musl | +0.10% | -0.08% | +0.49% |

Two further standalone builds kept the original output on the three corpora. Screening source chunks for plausible splices increased Lua cycles by 0.64–0.80% and musl by 0.91–1.50%. Restricting lookups to token lanes with continued gaps increased Lua cycles by 0.54–1.08%, with baseline controls of −0.06% to +0.50%. The per-size kernel improvement has yet to clear the whole-preprocessor gate. [Runs, source patches and hardware counters](followups.tar.xz)

## Full compiler verification after integrating the newline gather

Commit `1f2b21266` applies the qualified newline gather to parent `c1d531dc1`. All 2,742 debug objects and both compiler output streams matched on Lua, SQLite and musl at Tier 0 and Tier 1. The pinned Release build, baked-table check, three refinement seeds and 200,000-input lexer run passed. The existing locked 9700X measurements for the original revision cover all 336 isolated cases.

Two further source-window experiments check opening markers and final newlines together. Both passed 1,040 complete token-step oracle comparisons in each of three seeds, with protected token columns and source ends. This entry records their semantic checks.

[Counter samples, output comparisons, tests and measurement scripts](current-main-debug-objects.tar.xz)

## Preceding bytes in isolation and in a complete token step

The submitted kernel at `1f2b21266` reached parity with its exact parent `c1d531dc1` at all lane counts, strides and source extents. Three sweeps each included nine interleaved rounds per cell. A second sweep varied the token positions between two separated clusters and evenly spaced positions. Every kernel checked each lane against the source bytes.

A separate three-seed gate exercised the caller with token columns and source bytes ending immediately before protected pages. All four implementations returned the expected leading-space masks. The submitted caller lost at short token counts when tokens were 130 to 139 bytes wide. At two tokens with trigraphs disabled the median ratio was 8.84318. This input reads a partial column immediately before a protected page.

| Operation | Cases at parity | Median ratio | Largest ratio |
| --- | ---: | ---: | ---: |
| Submitted, isolated lookup | 336/336 | 0.56290 | 0.95307 |
| Submitted, complete token step | 844/1040 | 0.79843 | 8.84318 |
| Check both ends of each gap | 429/1040 | 1.03090 | 8.22851 |
| Check both ends and adjacent newlines | 437/1040 | 1.02648 | 8.74545 |
| Submitted, even spacing | 336/336 | 0.56109 | 0.90301 |
| 16-byte source regions, even spacing | 274/336 | 0.70115 | 1.75486 |
| 64-byte source regions, even spacing | 273/336 | 0.70077 | 1.75391 |
| Submitted, two clusters | 336/336 | 0.56455 | 0.90301 |
| 16-byte source regions, two clusters | 336/336 | 0.42359 | 0.90604 |
| 64-byte source regions, two clusters | 336/336 | 0.45307 | 1.00000 |

[Counter samples, output comparisons, tests and measurement scripts](submitted-kernels-and-token-steps.tar.xz)

## Repeated token offsets at byte zero

Commit `078229894` clears every active lane whose token begins at byte zero. When the source window used all 128 bytes, earlier code allowed byte 127 to supply a preceding newline for a second token at zero. The preceding revision failed 105 of 20,064 nondecreasing start sets at guarded source ends. The fix passed every case. All three refinement seeds passed the 608 permanent newline-mask checks, including 48 new repeated-zero cases. The final executable reproduced 2,742 parent debug objects and both compiler streams across Tier 0 and Tier 1 for Lua, SQLite and musl. All 22 selected hosted checks passed.

[Counter samples, output comparisons, tests and measurement scripts](leading-zero-offset-masks.tar.xz)

## Native token steps after correcting repeated offset zero

Revision `078229894` passed the isolated lookup on all 336 lane, stride and page-end combinations in three independent seeds. Each seed also compared the complete caller on 1,040 token and gap combinations at a protected end and with 128 bytes of padding. The corrected caller reached parity in 834 protected combinations and 352 padded combinations. Its largest protected loss was 8.48× on two widely spaced token starts. The bounded alternatives improved some short page-end cases but also missed the full per-size gate.

| Implementation | Input placement | At parity | Median ticks / original | Largest ratio |
| --- | --- | ---: | ---: | ---: |
| Corrected | Isolated lookup | 336/336 | 0.55859 | 0.94545 |
| Corrected | Protected end | 834/1040 | 0.78869 | 8.48372 |
| Corrected | 128 bytes of padding | 352/1040 | 1.02575 | 1.26700 |
| Bounded token columns | Protected end | 831/1040 | 0.54986 | 2.07536 |
| Bounded token columns | 128 bytes of padding | 176/1040 | 1.06383 | 2.30075 |
| Bounded columns and source | Protected end | 891/1040 | 0.21678 | 2.07246 |
| Bounded columns and source | 128 bytes of padding | 176/1040 | 1.07976 | 2.72527 |
| Expand starting offsets | Protected end | 829/1040 | 0.81134 | 8.54318 |
| Expand starting offsets | 128 bytes of padding | 290/1040 | 1.04289 | 1.34257 |
| Expand source bytes | Protected end | 811/1040 | 0.83242 | 8.54091 |
| Expand source bytes | 128 bytes of padding | 271/1040 | 1.06282 | 1.34761 |

[Counter samples, output comparisons, tests and measurement scripts](corrected-kernel-and-complete-steps.tar.xz)

## Token columns ending at protected pages

On the 9700X, keeping short token-column loads within their occupied page reached parity in 988 of 1,040 guarded caller cases. The largest ratio fell from 8.42 to 1.27. With 128 bytes of accessible padding the same version reached 426 of 1,040. Each result is the median of three seeds on the complete step. All 20,064 independent kernel cases and every complete caller result agreed.

| Reader | Accessible padding in bytes | At parity out of 1,040 | Median ticks / old reader | Maximum ratio |
| --- | ---: | ---: | ---: | ---: |
| Submitted | 0 | 842 | 0.81848 | 8.41929 |
| Submitted | 128 | 334 | 1.03160 | 1.27896 |
| Bounded token columns | 0 | 988 | 0.52195 | 1.26884 |
| Bounded token columns | 128 | 426 | 1.00966 | 1.23778 |
| Bounded columns and one active gap | 0 | 957 | 0.51613 | 1.29146 |
| Bounded columns and one active gap | 128 | 313 | 1.02413 | 1.30733 |

[Counter samples, output comparisons, tests and measurement scripts](bounded-column-crossings.tar.xz)

## Complete preprocessing after correcting zero-offset line starts

Native Release revision `078229894` passed its three refinement seeds, baked-table check and 200,000-input lexer run. Preprocessed output hashes and diagnostics matched on Lua, SQLite and musl. In five paired rounds of four processes per executable copy, SQLite took 0.585% more user cycles than the base. Two copies of each binary contributed to each per-round median.

| Corpus | Candidate cycles | Parent control |
| --- | ---: | ---: |
| Lua | -0.234% | -0.047% |
| SQLite | +0.585% | -0.050% |
| musl | -0.112% | -0.093% |

[Counter samples, output comparisons, tests and measurement scripts](complete-zero-offset-preprocessing.tar.xz)
