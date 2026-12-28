# Wrong code of the torture suite: calls without a prototype, `va_arg`, `typeof` (buster#5637, 2026-12-28)

Compile times of [buster14a/buster#6661](https://github.com/buster14a/buster/pull/6661) against its base on the Ryzen 7 9700X, with
`wf_bench --sweep`: eight code placements, four fresh copies a build, the order main, head, head, main. Both drivers are within the 1% gate.

| driver | corpora | mean ratios | slowest placement |
| --- | --- | --- | --- |
| `buster-cc` | sqlite3, shell, lua33, musl1336, ctest220 | 0.9983 to 1.0009 | 1.0047 |
| `buster-opt -O2` | the same | 0.9980 to 1.0016 | 1.0064 |

- `sweep-cc.md`, `sweep-opt.md`: the reports, with every placement.
- `manifest-*`, `revisions-*`, `machine-*`: the inputs' hashes, the commits and trees, and the processor.
- `raw-*.tar.xz`: every sample, and the runs' logs (in `ARCHIVED.tsv`). `wf_bench --sweep report DIR` reads them.

The timed head is `1fdf1eca9`. The commits behind it on the pull request add one comparison in B1's `va_arg`, which only `buster-opt` runs, and tests.
