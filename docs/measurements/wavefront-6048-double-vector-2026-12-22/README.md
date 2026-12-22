# Vectors of one double as arguments: compile time (buster#6048)

`buster-wf-cc` at `65fcd8c8` (head) against `f28430df` (base, its merge base), on the 9700X under its lock, 2026-12-22.
The change gives a vector of one `double` its own System V class, in memory as an argument. The question here is whether
the lowering of every other call got slower.

**Result: no difference.** Head over base is 0.9997 over seven corpora and eight placements; no corpus's mean is above 1.0006.

`sweep.txt` (`scripts/sweep.py`): `wf_bench --pair --copies 4 --reps 9`, cold processes, after-itself ratios of the
copies' means. Single cells reach 1.0051, inside the 0.5% to 1.65% by which base's own four copies differ at one placement.

`counts.txt` (`scripts/counts.sh`): user instructions, mispredicts and cycles, `perf stat -r 15`, placement 0, one file an
arm, and the first 16 digits of the objects' SHA-256. Instructions grow by 0.001% (`shell.c`, Lua) to 0.008% (`lnk.c`), and
the objects of all seven corpora are the same in both arms.

**Placements.** `wf_bench --check-placements` (`build.log`) exits 1. The five hot functions have distinct addresses at the
eight pads, the same in both arms. The two warm functions `wf_handle_directive` and `wf_warp_inactive_if` are 672 bytes
further on in head at pad 0 only, where they take the page offsets that they also have at pad 528: for them those two pads are
one placement in head. The other six pads match, and their mean ratio is 0.9994.

The scripts are those of `wavefront-6029-aligned-args-2026-12-22`. `scripts/build.sh` builds both arms with the staged Clang
and each tree's own `drivers.flags`; `sums` has the drivers' SHA-256. `pairs/` has every sample.
