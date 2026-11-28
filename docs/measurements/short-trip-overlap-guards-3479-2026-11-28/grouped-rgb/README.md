# Guarding grouped RGB loads

PR [#3707](https://github.com/buster14a/buster/pull/3707) at `d25f98e06b47bf2f62211a5e5ec3a1d2fe85c8cd` uses one range test for a store and the three byte fields of one RGB input stream. The earlier revision was `ae6bdce808a7661c7e42ab2e4caf9cc60f6a19d1`. Its six callee-saved pushes and six pops disappear from the Zen 5 RGB function. All 25 kernels pass strict code certification on both targets. The complete kernel translation unit reports 29 spill stores and 42 reloads, against 24 and 35 before. The counts include cold paths and other kernels.

## Native timings

On the locked 9700X, one executable placed the scalar, preceding and grouped functions at the same address modulo 64. Each of four placements covered 25 original trip counts. The benchmark checked the original Clang digest at every trip count and timed 131,072 calls per cell. The table uses the median paired ratios of rounds 1 through 4 at each placement, then gives their range. Round 0 warmed the process.

| Elements | Grouped vs preceding revision | Grouped vs scalar |
| ---: | ---: | ---: |
| 1 | −10.0% to +11.1% | +12.5% to +25.0% |
| 4 | −6.3% to −2.7% | −0.1% to +6.1% |
| 7 | −2.2% to −2.1% | +4.5% to +5.1% |
| 15 | −1.6% to −1.5% | +4.5% to +4.7% |
| 16 | −26.1% to −21.7% | −72.4% to −72.3% |
| 32 | −16.8% to −13.5% | −84.1% to −79.7% |
| 257 | −4.1% to −2.6% | −92.8% to −92.5% |

The grouped change helps RGB from its first full vector at all four placements. Its short scalar path still has a trip-test branch and saves and reloads the bound in the loop. The earliest calls remain sensitive to placement.

The vectorizer passed 2,555 checks at both seeds and the unroller passed 5,947. A separate sequential oracle compared entire byte arrays for 34,710 lengths and input/output displacements per target. The tests cover the last byte of each strided group, exact adjacency and overlaps in either direction.

The archive contains the generated objects, link addresses, four runnable images, original benchmark sources and receipts. Extract it and run `bash native.sh` on the configured benchmark host to repeat the four comparisons. Run `python3 summarize.py receipts` to reproduce `results.tsv`. The source benchmark and scalar objects come from the parent measurement in this directory.
