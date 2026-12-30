# `buster-ld`: linker scripts that name absent sections (buster#6974)

30 December 2026, Ryzen 7 9700X. [buster#6990](https://github.com/buster14a/buster/pull/6990).

**Result:** all 36 rows of `wf_bench --linker` are within their limits. Together they read 0.9974 [0.9921, 1.0032].

Head `dee482872` over its base `c4efe2b57`, `main` right after buster#6939, which moved the linker onto `os.h`. The change is in the
code for `-T` alone, and no row has such a link, so this says that the other code didn't get slower where it moved. The tables are in
`report.md`, the raw samples in `results.tgz`.

`before-6939/` has the comparison of the older head `aa61b7ff5` over `ef7f31cd4`, before that move: 0.9989 [0.9957, 1.0035].
