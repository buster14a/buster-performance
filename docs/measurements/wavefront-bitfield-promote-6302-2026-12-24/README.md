# Bit-field promotion in unevaluated operands (buster #6302, #6024, PR #6354)

`wf_bench --sweep` on the 9700X, default corpora (`sqlite3`, `shell`), head `a9d16d5a9` over its base `1b28bb59b`.
Both drivers are within the 1% gate. `cc/` is `buster-wf-cc`, `opt/` is `buster-wf-opt -O2`; each has the sweep's
`report.md`, `manifest`, `machine` and raw results.

| Driver | sqlite3 mean | shell mean | slowest placement |
| --- | --- | --- | --- |
| buster-wf-cc | 0.9999 | 1.0016 | 1.0070 |
| buster-wf-opt -O2 | 1.0013 | 1.0010 | 1.0032 |
