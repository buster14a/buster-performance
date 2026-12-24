# Pragmas in function bodies (buster#6139, buster#5954), 2026-12-24

The pull request, [buster#6389](https://github.com/buster14a/buster/pull/6389), looks for a pragma's token once a tile, 64 tokens at a
time, in both drivers. None of these units has a pragma inside a function, so what was measured is that test's cost and the moved code.
AMD Ryzen 7 9700X, `wf_bench --sweep`, under the machine's lock.

- `cc/`: `buster-wf-cc` on `sqlite3` and `shell`. Within the 1% gate, the slowest placement reads 1.0056 (`table.md`).
- `opt/`: `buster-wf-opt -O2` on the same. Within the gate, the slowest reads 1.0050 (`table.md`).
- `small-partial/`: `buster-wf-cc` on `lua33`, `musl1336` and `ctest220`, stopped after six of the eight placements, because five pull
  requests are timed together instead. It decides nothing by itself. `python3 ratios.py small-partial/raw` gives:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | mean |
| --- | --- | --- | --- | --- | --- | --- | --- |
| lua33 | 1.0016 | 1.0076 | 0.9982 | 1.0062 | 1.0011 | 1.0015 | 1.0027 |
| musl1336 | 0.9958 | 1.0001 | 0.9970 | 1.0032 | 1.0020 | 0.9987 | 0.9995 |
| ctest220 | 1.0011 | 0.9984 | 1.0018 | 1.0069 | 1.0006 | 0.9994 | 1.0014 |

`ratios.py` divides the median of both head arms' samples after themselves by that of both main arms (its `pooled` lines). It isn't the
sweep's own computation: on `cc/` it is within 0.0021 of the table at every placement.

The heads differ: `cc/` is the pull request's first commit over `ce8d26ea8`, and the other two are `2fe8bd1c6`, the merge with
`9c22dcb85`. Between them the pull request's own compiler code is the same.
