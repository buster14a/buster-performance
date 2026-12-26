# Directive name masks after #5717 (buster#6487)

[buster#6487](https://github.com/buster14a/buster/pull/6487) classifies the bytes of directive names with one signed
bound per six-bit index. `main` then took the #5717 fix, which also changes `wf_handle_directive`, so the merged code was
timed again. The [earlier record](../wavefront-name-bounds-followup-2026-12-26) has the previous sweep.

- Base: buster `1f9e8559c`. Head of `cc`: `53efd9404`. Head of `opt`: `3550f7940`, which adds only two lines of
  `tests/wavefront/equiv/layer.tsv` and two counts in a guide.
- Machine: Ryzen 7 9700X, under its lock, eight pads.

| Driver | Corpora | Throughput, geometric mean | Placements faster | Slowest placement |
| --- | --- | --- | --- | --- |
| `buster-wf-cc` | eight | +0.272% | 51 of 64 | 1.0041 |
| `buster-wf-opt -O2` | five | +0.122% | 26 of 40 | 1.0039 |

`wf_handle_directive` and `wf_warp_inactive_if` stand at other page offsets in the head on every pad, so the ratios
include placement effects.

`cc/` and `opt/` have the report, the manifest with every driver's SHA-256, the run's log and the raw samples. To repeat:

    BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk \
      build/wf_bench --sweep build build/sweep-6487 /tmp/wf-inputs
    BUSTER_SWEEP_DRIVER=buster-wf-opt BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220 \
      build/wf_bench --sweep build build/sweep-6487-opt /tmp/wf-inputs

`gates/` has the local gates, run in a cloud container. `g-w1.log` passed `build` and `self`, then stopped at `tile`
because the container had no `X11/extensions/Xfixes.h`. With the headers installed, `g-w1b.log` passed the other default
gates but `opt` and `san`, and `g-w2.log` passed those two. `g-equiv2.log` is `equiv` with the two new lines of `layer.tsv`.
