# `buster-ld`: one option table, `--require-defined`, `--exclude-libs` ([buster#6684](https://github.com/buster14a/buster/pull/6684))

Ryzen 7 9700X, 28 and 29 December 2026. Base `e0c6b1fbe` (main), head `0d13556c6`. `wf_bench --linker`, one comparison after
the review, for buster#6638, #6640 and #6641.

- **34 of 35 rows are within 1%:** 19 of the 20 whole links and all 15 relinks. Every whole link's output is the same file.
- **One row is undecided after eight holds:** `synth_o` (512 C objects, `-O2`) on the default lanes, 1.006 [1.002, 1.010]. That
  is no pass under the rule this comparison was timed by, 1% for every row. The same input on one lane is within it, 1.002 [1.000, 1.004].
- **Geometric means:** 1.000 on the default lanes and 1.000 on one lane.
- **The rule changed while it ran.** Since buster#6931 `synth_o` on the default lanes is one of 18 noisy rows with a limit of 2%
  each and 1% for their mean. The table's 18 numbers have a geometric mean of 1.0005. That is worked out by hand from the
  table, has no interval, and doesn't replace the command's own line.
- **Not timed:** the head together with buster#6480, #6630, #6660, #6670 and #6685, which main has gained since.

[`report.md`](report.md) is the command's report, `manifest` has the hashes of the programs and the sources, and
`ARCHIVED.tsv` says where the raw samples and the log are.
