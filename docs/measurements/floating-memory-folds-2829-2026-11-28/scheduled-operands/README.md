# Scheduling loads for floating comparisons and precision changes

The candidate starts from PR 3645 at 9d6fa411b. It folds only a comparison-adjacent load, leaves both independent loads early when materializing floating equality or inequality, and keeps a separate frame load when folding a scalar precision conversion would replace it with a dependency-breaking instruction. Existing memory-ordering and single-use checks still apply. Both BURS and maximal munch were exercised, including new cases for independent loads and an intervening pure value. The selector passed 1,530,046 checks and the emitter passed 379,991.

All 33 Lua objects and the linked Lua executable matched the original pre-fold parent on both output architectures. The complete array-suite objects, with all 25 functions apiece, matched the previously measured PR head byte for byte for the default and unrolled pass sets on each target. The original timing and Clang comparisons for those images are in the corrected-suite record. Each SQLite binary matched the frozen mix1 hash on the 9700X.

The table gives the median of eight interleaved candidate/parent user-cycle changes on CPU 2 under the project lock. Ordinary means the normal link. The other four links insert a 64-byte-aligned section before the compiled unit containing the indicated number of NOP bytes.

| Target | Text padding | Paired cycles | Pairs lower |
| --- | --- | ---: | ---: |
| znver5 | ordinary | +0.2060% | 0/8 |
| x86-64 | ordinary | +0.0910% | 3/8 |
| znver5 | 0 | +0.1070% | 1/8 |
| x86-64 | 0 | +0.2540% | 2/8 |
| znver5 | 16 | -0.8917% | 8/8 |
| x86-64 | 16 | -0.0373% | 4/8 |
| znver5 | 32 | +0.2325% | 2/8 |
| x86-64 | 32 | -0.3653% | 7/8 |
| znver5 | 48 | -0.7247% | 8/8 |
| x86-64 | 48 | +0.5677% | 0/8 |

All 160 timed process results and 20 independent hashes are in receipts.tar.xz. Extract it and run `python3 summarize.py receipts` to regenerate sqlite.tsv. The per-file digests include both the program objects and the executables. The input image manifest, native runner, source change and test summaries are included.

The SQLite object changed 19 of 1,420 function bodies on both targets. Each changed function became shorter. sqlite3VdbeExec retained its original bytes and entry address within each pair. Retired instructions fell 0.020% at all five placements on both targets. SQLite used more cycles in all eight ordinary Zen 5 pairs and all eight 48-byte x86-64 pairs. Those observations leave the no-program-regression criterion open.
