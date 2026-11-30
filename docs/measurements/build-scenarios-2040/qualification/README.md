# Benchpress smoke qualification

These blocks use Buster at
[eaa582836e416131a497c6e52f9a14d1ff5a9713](https://github.com/buster14a/buster/tree/eaa582836e416131a497c6e52f9a14d1ff5a9713)
on both sides, with Release, LLD, the staged Clang 23.1.4 toolchain,
disabled compiler cache and CPUs 0 through 7 on the Ryzen 7 9700X.
These A/A observations exercise the harness. No speedup or regression
verdict is inferred.

## Clean unity, November 30, 2026

The two sides ran 73 Ninja edges, 65 compiler driver compile commands,
one link and one bake each. Both produced the same executable SHA-256
and passed the baked-table and no-op controls. Measured wall time was
71.92 s and 72.07 s. The full worker occupied the lock for 146.38 s plus
wrapper preflight and evidence sealing.

The [raw receipts](aa-clean-unity/) include the observed commands,
outputs, timings, and pre/post host snapshots. The exact runnable
source hashes for this smoke attempt are in
[aa-clean-harness.sha256](aa-clean-harness.sha256). This attempt preceded
the observer's regeneration handling. Its envelope was completed with
the required BMF limitations declaration after the run. The first-party
Buster reader validated all 42 resources against their original hashes.
