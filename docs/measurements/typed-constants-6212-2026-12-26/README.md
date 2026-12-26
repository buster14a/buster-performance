# Types of suffixed macro constants and of `#if`'s constants (buster#6212)

`wf_bench --sweep` of buster `dba9f893e` over its merge base `f7c7ae062` on the Ryzen 7 9700X, for
[buster#6527](https://github.com/buster14a/buster/pull/6527). Both drivers are within the 1% gate: the means are 0.9991 to
1.0014 for `buster-wf-cc` (`cc/`) and 0.9999 to 1.0004 for `buster-wf-opt -O2` (`opt/`). Each folder has the table, the
manifest and the raw samples.
