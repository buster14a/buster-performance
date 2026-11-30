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
