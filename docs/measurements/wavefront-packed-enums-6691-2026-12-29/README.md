# Packed and aligned enums (buster#6691, PR 6936)

2026-12-29. Head 00659a0f6 over its merge base with `main`, 345f11aa3.

`sweep-cc/` and `sweep-opt/`: `wf_bench --sweep` on the Ryzen 7 9700X, eight placements, `sqlite3` and `shell`. Both are within the 1% gate: the slowest
placement reads 1.0024 for `buster-cc` and 1.0048 for `buster-opt -O2`, and the averages lie between 0.9995 and 1.0013.

`tools/enumfuzz.py DRIVERS SEED N`: N files of 14 random enums each, with `packed`, `aligned`, both or neither, in front of the tag, behind the body or in
both places, at the edges of the integer types. It compares sizes, alignments, layouts and values with the code of clang 23.1.4. 960 files, no difference.
It needs `S`, a scratch directory with the drivers.
