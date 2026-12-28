# A vector in braces is the whole vector: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6658](https://github.com/buster14a/buster/pull/6658)

**Both drivers are within the 1% gate, with no difference beyond what main shows against itself.**

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9998 | 1.0063 | 1.0009 |
| `buster-cc` | shell | 0.9995 | 1.0009 | 1.0008 |
| `buster-opt -O2` | sqlite3 | 1.0004 | 1.0037 | 0.9988 |
| `buster-opt -O2` | shell | 1.0019 | 1.0062 | 0.9988 |

Head `485843ee96a586576d52f325973a84beae7b0cbc`, base `26eed78a321f702485760b73c74c60c3e36da580`. `1b70cff35` behind that head changes only a
fixture. `sweep/cc` and `sweep/opt` have each sweep's manifest with the hashes of the drivers and the inputs, its raw samples, its
log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_BASE=26eed78a321f702485760b73c74c60c3e36da580 build/wf_bench --sweep build DIR INPUTS 485843ee96a586576d52f325973a84beae7b0cbc
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=26eed78a321f702485760b73c74c60c3e36da580 \
    build/wf_bench --sweep build DIR INPUTS 485843ee96a586576d52f325973a84beae7b0cbc
```

## The head that the review cleared

`sweep/cc-merged` is `buster-cc` again, for `ef4545eb0ff3028814354c43d8900c8d1a007de1` over its merge base
`100934651f685136b7fdc3593431f3b2d56f5768`. `main` had changed 967 functions and objects of `buster-cc` since the first sweeps
(`same-code`), so those don't measure this binary. Within the gate: sqlite3 1.0000 and shell 0.9983 on average, slowest
placement 1.0027.

`sweep/opt-merged` is `buster-opt -O2` for the same head and base. Within the gate: sqlite3 1.0003 and shell 0.9996 on average,
slowest placement 1.0027.
