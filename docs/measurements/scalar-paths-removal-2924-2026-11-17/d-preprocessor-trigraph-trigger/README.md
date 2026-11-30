# Preprocessor spelling-cleaner reach

The baseline is `a52f71bc1f09ade27570233b019b3da4b9c7df77`. The census patch records calls with their physical spelling widths and language-mode flags. The runner covered Lua, SQLite and musl through normal Tier 1 compilation and standalone preprocessing. [Issue #3439](https://github.com/buster14a/buster/issues/3439)

| Corpus | Compiler calls | Preprocessor calls | Longest input |
| --- | ---: | ---: | ---: |
| Lua | 0 | 0 | — |
| SQLite | 0 | 0 | — |
| musl | 15 | 26,004 | 3 |

Musl preprocessing reached the cleaner 25,989 times with a one-byte spelling and 15 times with a three-byte spelling. All those calls enabled trigraphs. The trigger sent lone question marks through the scalar cleaner even though they cannot be trigraphs.

The first experiment copied ordinary spans in AVX-512 packets. It reproduced every output on protected-page tests but cleared only 553 of 1,760 median timing cells. Dense trigraph events and masked accesses close to protected pages explained the large misses. The archive preserves its exact code and observations.

The next experiment made the trigger recognize an actual trigraph across packet boundaries. It cleared 1,303 of 2,112 timing cells, with strong gains on single question marks in ordinary storage. The prototype benchmark copies an unchanged spelling into its output buffer to compare bytes. The production caller can return the original spelling directly. Candidate `6740d21cfeeda2d6ad87bb4b50596fba7becbd2d` also skips the trigraph lookup for short spellings and packets with no possible tail.

Both native builds passed the 40,000-sample guarded spelling test. The exact candidate added tests for all 256 possible tail bytes at both crossing positions. Full Clang differential runs returned 1 on both builds and had identical option-set differences.

A byte census verified that all 25,989 one-byte musl spellings were ASCII
question marks. The exact trigger improved both isolated one-byte cases,
with candidate-to-baseline ratios of 0.6517 on aligned input and 0.8891
against a protected page. It cleared 1,193 of 2,112 total timing cells.
Across five paired whole preprocessing runs, all preprocessed bytes and
diagnostics matched. Median user cycles changed by −6.031% on Lua, +2.074%
on SQLite and −0.343% on musl. Lua and SQLite never called the cleaner on
these inputs. These whole-driver numbers require a same-binary control to
distinguish layout or noise from a repeatable difference.

A fused AVX-512 cleaner cleared 1,357 of 1,760 timing cells. It matched the
existing cleaner on the guarded differential cases but lost on short
widths and raw-string shapes. The cleaner still handles genuine splices.

The controlled eleven-round repeat reported changes in median wall time
and user cycles of +0.637% and +0.241% for Lua, +0.768% and +0.362% for
SQLite, and −0.181% and −0.064% for musl. These changes are inside the
observed same-binary ranges. Retired instructions changed by +0.021%,
−0.010% and −0.049%, respectively. The broader isolated timing misses
remain.

A narrower trigger excluded trigraph candidates on spellings shorter
than three bytes, keeping the older conservative trigger at all other
lengths. It passed 1,195 of 2,112 timing cells and reduced the largest
median ratio from 3.387 to 1.183. It did not clear the per-size gate.

## Returning the spelling pointer

The revised isolated harness follows the production API. It returns the
original pointer for unchanged spellings and compares the resulting bytes
outside the timed loop. Each cell has two interleaved measurements of the
baseline binary. The printer harness includes the previous preliminary
scan and adds plain and escaped-string inputs as controls.

| Experiment | Cells at or below the mean of the two baseline medians |
| --- | ---: |
| Exact spelling trigger | 675 / 2,112 |
| Cache-line-aligned spelling trigger | 930 / 2,112 |
| One exact scan in the printer | 1,922 / 2,816 |
| One cache-line-aligned scan in the printer | 2,065 / 2,816 |
| Aligned scan with an additional mask fast path | 1,581 / 2,816 |
| Two scans, excluding short trigraph candidates | 1,009 / 2,816 |

The unaligned printer scan took 47.480 times the baseline ticks on a
65-byte unchanged input ending at a protected page. Cache-line alignment
cut that case to a worst protected plain-input ratio of 1.555, and improved
every lone-question case at both placements. Other shapes still missed
parity. The exact combined scan matched preprocessed bytes and diagnostics
on Lua, SQLite and musl against `47cc9384d45e89a3fda5710723cb327fa593a51b`.
Those whole-corpus wall and user-cycle medians were within their respective
same-binary ranges.

## Short spellings in the printer's batch check

The narrower change in `0089fa66f02776424afdf76f213fa4c636e09f13` keeps
spellings shorter than three bytes eligible for batched printing when
their only special byte is a question mark. The check still reports
possible backslash splices at all widths. It now exits once any spelling
could need cleaning. The scalar cleaner remains available for genuine
edits and for other callers.

Merely bypassing the individual question token after entering the
general loop cut median cycles by 3.627% on 70,000 lines containing an
ordinary question token. Excluding short question spellings while
checking the batch cut that workload's cycles by 46.309%, but increased
cycles by 2.021% with a real trigraph on each line. Ending the scan after
its first possible edit reduced cycles by 48.681% and 5.480% on the two
workloads, respectively. The dense plain-token control increased by
1.024%, above its observed same-binary upper bound of 0.807%.
The dense backslash-splice control increased by 0.408%, within its
observed same-binary range. All four synthetic outputs matched.

The final version matched Lua, SQLite and musl preprocessing bytes and
diagnostics with and without line markers. The table reports the median
of 11 interleaved comparisons to the mean of the same-binary baselines
in each round. Changes on Lua and SQLite were within their observed
same-binary ranges.

| Workload | `-E` wall | `-E` cycles | `-E -P` wall | `-E -P` cycles |
| --- | ---: | ---: | ---: | ---: |
| Lua | −0.684% | −0.305% | +0.938% | +0.295% |
| SQLite | +0.198% | +0.211% | +0.798% | +0.471% |
| musl | −0.970% | −2.237% | −0.786% | −2.501% |

The guarded spelling check passed 40,000 spellings. The printer checks
passed 4,000 guarded batches and 260 prints across 65 alignments and both
trigraph modes. The full native `test-preprocessor --clang` exited 1 on
both builds. The Clang option-set mismatches were identical on both
builds with the fuzz cases disabled, and the full runs reported a
missing fuzz comparison result on both builds.
