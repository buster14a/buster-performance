# Tokens and names of any length (buster#5971, #6175)

Measured for [buster#6404](https://github.com/buster14a/buster/pull/6404), head `383d3b70c` over `ee9bb872c`: `#`, `##`,
`__FILE__` and names of more than 255 characters are no longer cut.

- **Time** on the 9700X (`wf_bench --sweep`): [`buster-wf-cc`](cc/table.md), all eight corpora. Raw rows are in `cc/raw`.
- **Instructions** ([`instructions.txt`](instructions.txt), `scripts/count.sh`, ten runs a line at placement p0): +14,450 of 106 million
  (0.014%) on `sqlite3.c`, +132 of 20 million on `lvm.c`, +54 of 6.2 million on `lparser.c`, with the same branch misses. So
  the sweep's means of 1.0005 to 1.0029 are the code's placement, not its work.
- **Generated programs** (`scripts/names.py SIZES DRIVER...`): two names of 20 to 40,000 characters that differ in the last
  one only, as objects, parameters, members, enumerators, typedefs, macros, labels and header guards. 110 compiles by
  `buster-wf-cc`, `buster-wf-opt` at both levels and the ASan+UBSan build print what clang's do.
- **Random operands** (`scripts/strs.py SEED COUNT DRIVER...`) of `#` and `##`, up to 140,000 characters, around 1,024, 4,096
  and 65,536: with buster#6398 merged in, which reads numbers of more than 255 digits, 2,100 of 2,100 give clang's bytes (seeds 1
  and 2 on `bba709299`, seed 7 on `383d3b70c` with #6390 and #6381 merged in,
  too). Without it, 244 of the first 300 differ, and each one that was reduced came down to such a number.
- **Objects:** 1,804 units of the RAD Debugger, SQLite, Lua, c-testsuite, musl and the value fixtures at `-O0` and `-O2`
  are `main`'s, byte for byte.
- **Planted faults** (`scripts/planted.py`): `long_tokens.c` finds each of 11, one or more in each route of the two stringizers,
  the paste, `__FILE__` and the names' length. Its first version missed three, all in `wf_pp_stringify_soa_cold`.
