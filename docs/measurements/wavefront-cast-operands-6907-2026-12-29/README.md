# What a cast's operand is (buster#6907, PR 6930)

2026-12-29. Head 1e4971653 over `main` 4e00ea1a9.

`sweep-cc/` and `sweep-opt/`: `wf_bench --sweep` on the Ryzen 7 9700X, eight placements, `sqlite3` and `shell`. Both are within the 1% gate: the slowest
placement reads 1.0049 for `buster-cc` and 1.0046 for `buster-opt -O2`, and the means lie between 0.9984 and 1.0008.

`tools/castmat.py DIR`: 30 operands cast to 21 types in 7 places, 4,410 units, with `buster-cc` and `buster-opt` in DIR, against clang 23.1.4 and gcc.
Before the change 45 casts were wrong in up to four places each. After it both drivers agree with the two compilers on every unit where those agree;
on 7 units clang and gcc differ. It needs `S`, a scratch directory.
