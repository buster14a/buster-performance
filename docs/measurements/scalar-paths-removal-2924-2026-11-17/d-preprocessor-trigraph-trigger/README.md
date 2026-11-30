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
