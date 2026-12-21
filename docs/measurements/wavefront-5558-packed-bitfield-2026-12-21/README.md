# Wavefront: packed bit-fields that cross their unit (#5558)

[buster14a/buster#5558](https://github.com/buster14a/buster/issues/5558). Base `e5323c4bbd6ec59f2962a53df7563e0db8234e18` (main), head `0a9b797c63642c6311d7f7c8797efeba17dca339`
(branch `claude/admiring-tesla-fmymn5`). The change adds split load/store emitters for bit-fields of packed structs
whose bits cross the end of their unit, and a ninth-byte write to the static initializer of such a `long` field.

Measured on benchpress (Ryzen 7 9700X) under `exclusive.sh`, 2026-12-21, with the 9700X job's Clang 23.1.4; both
compilers built by `run.sh` with `-O3 -march=znver5` as in `docs/commands/wavefront.md`; input `sqlite3.c`
(9,507,037 bytes, SHA-256 `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`).

| | after itself (median, ms) | q1 | q3 | ratio to base |
| --- | --- | --- | --- | --- |
| base | 8.996 | 8.965 | 9.022 | 1 |
| head | 8.991 | 8.980 | 9.034 | 0.9995 |

`wf_bench --pair`, 31 rounds after a warm-up round, two runs of each arm in a row; after another arm the ratio is
0.9989. The two compilers' `sqlite3.c` objects are byte-identical (`cmp` in the same hold). `base version exit 1`
in `run.log` is the driver refusing `--version`, not a failed build.

Files: `run.sh` (the script), `run.log` (its output, the lock-wait lines dropped), `pair.raw` (wf_bench samples).
