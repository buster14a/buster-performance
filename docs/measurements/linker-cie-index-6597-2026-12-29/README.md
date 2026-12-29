# `buster-ld`: `.eh_frame` CIE index (buster#6597)

29 December 2026 · Ryzen 7 9700X · [PR #6670](https://github.com/buster14a/buster/pull/6670), issue #6597

**Within the 1% gate:** all 20 rows of whole links and all 15 of relinks. The geometric mean of the head over its base is
0.999 on the default lanes and 1.000 on one lane, and every output is the same.

Head `10c3739eb`, base `d7d6075c3`. `report.txt` is what `wf_bench --linker report` said, `manifest` has the hashes of the
programs and the inputs, and `results.tgz` the raw samples of each hold.
