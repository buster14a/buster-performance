# `&__extension__ x` and repeated include directories: compile time (buster#6697, buster#6574)

[buster14a/buster#6697](https://github.com/buster14a/buster/pull/6697) lets the scan for variables whose address is taken read past keywords, and
searches a directory that the command line gives twice only once. Compile times against its merge base on the Ryzen 7 9700X, `wf_bench --sweep`:
eight code placements, four fresh copies a build, the order main, head, head, main. Head `8de1b57ec`, base `3865fa028`.

| driver | corpora | mean ratios | slowest placement |
| --- | --- | --- | --- |
| `buster-cc` | sqlite3, shell, lua33, musl1336, ctest220 | 0.9990 to 1.0013 | 1.0066 |
| `buster-opt -O2` | sqlite3, shell | 0.9999 and 1.0010 | 1.0029 |

Behind that head `main` was merged with buster#6688, which made one scan of the two that this change touches. Under Intel Pin (`buster-cc`, padding
2112) the merged head `de0498ece` executes 109,074,328 instructions for `sqlite3.c`, 0.07% more than its base `02fd8c2d1`, and 39,343,792 for
`shell.c`, 0.05% more: 56,054 and 13,531 of them in `wf_scan_addr_taken_cold`, 23,004 and 6,314 in `wf_structure_tile`.

- `sweep-*.md`: the reports, with every placement. `manifest-*`, `revisions`, `machine`: the inputs' hashes, the commits and trees, the processor.
- `raw-*.tar.xz`: every sample (the larger one is in `ARCHIVED.tsv`).
