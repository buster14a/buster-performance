# `wf_bench --sweep`: a real change and a planted delay, 2026-12-23

The first two sweeps of `wf_bench --sweep` (buster `tools/wavefront/wf_bench_sweep.c`), on the Ryzen 7 9700X under its lock:
`buster-wf-cc` on `sqlite3.c` and SQLite's `shell.c`, eight pads, arms in the order main, head, head, main, two fresh copies an
arm, 25 rounds. The samples, logs and settings are in the archives.

## buster#6211, which should pass

`buster-wf-cc`, head `071a94f04` over its base `81b11189a` on the Ryzen 7 9700X (`wf_bench --sweep`): after-itself medians in the order main, head, head, main, four fresh copies a build.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9910 | 0.9995 | 0.9964 | 0.9972 | 1.0019 | 1.0020 | 1.0059 | 1.0042 | **0.9998** | 1.0059 | 1.0006 | 2.27% |
| shell | 0.9972 | 0.9982 | 1.0031 | 1.0005 | 1.0018 | 1.0027 | 1.0032 | 1.0036 | **1.0013** | 1.0036 | 1.0012 | 1.64% |

Within the 1% gate: the slowest placement reads 1.0059.

One hold of the lock, 41 s for the eight pads. That change's own session measured a slowest placement of 1.0080 over more
corpora.

## The control, which must fail

The same head with an empty loop of 200,000 turns at the start of every compile (commit not published), over #6211's merge.

`buster-wf-cc`, head `5e20f459d` over its base `071a94f04` on the Ryzen 7 9700X (`wf_bench --sweep`): after-itself medians in the order main, head, head, main, four fresh copies a build.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0044 | 1.0048 | 1.0036 | 1.0031 | 0.9999 | 1.0076 | 1.0041 | 1.0036 | **1.0039** | 1.0076 | 1.0004 | 2.09% |
| shell | 1.0113 (first 1.0118) | 1.0124 (first 1.0115) | 1.0100 (first 1.0116) | 1.0127 (first 1.0120) | 1.0087 | 1.0189 (first 1.0130) | 1.0112 (first 1.0117) | 1.0085 (first 1.0113) | **1.0117** | 1.0189 | 1.0019 | 1.30% |

**Over the 1% gate**: the slowest placement reads 1.0189.

The exit status was 1. The seven cells over 1% were timed again with twice the copies, and the table keeps the first ratio
beside the one that decides.
