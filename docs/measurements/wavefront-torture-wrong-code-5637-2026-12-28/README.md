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

## The reviewed head

Main was merged behind the timed head, so `buster-cc` was timed again at `8c31a30a8` over `1c4e6c05d` (`sweep-cc-final.md`): sqlite3 0.9994, shell 1.0001, the
slowest placement 1.0011.

`wf_bench --sweep` refuses that base for `buster-opt`: two of its eight paddings put `wf_opt_ssa_finalize` at one place of its page. Counted under
Intel Pin instead (one build at padding 2112, `-O2`), the change runs the same instructions more in both pairs, in the same functions:

| unit | `87f7c0909` to `1fdf1eca9`, timed | `1c4e6c05d` to `8c31a30a8`, reviewed |
| --- | --- | --- |
| sqlite3 | 388,603,129 to 388,631,304 (+0.007%) | 388,828,771 to 388,856,236 (+0.007%) |
| shell | 113,614,422 to 113,626,182 (+0.010%) | 113,696,284 to 113,706,940 (+0.009%) |

In sqlite3 those are 11,732 in `wf_kw_kind_for_eng` (the comparison with `typeof`), 10,603 in `wf_ty_decay_array` and 4,192 in
`wf_check_va_list_cold`, in both pairs.
