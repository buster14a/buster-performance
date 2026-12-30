# Prototypes with an unknown type that nothing calls (buster#6494, #5564; PR 6992)

2026-12-30. Head 82f0b4c00 over main 7bb719935.

- `sweep-cc/`, `sweep-opt/`: `wf_bench --sweep` on the Ryzen 7 9700X, after the review. Within the 1% gate: the slowest placement reads 1.0066 for `buster-cc` (five
  corpora) and 1.0084 for `buster-opt -O2` (`sqlite3.c`, `shell.c`). `raw-*.tar.xz` have the samples.
- `tools/protofuzz.py`: random parameter lists against clang. Of 6,491 wrong ones of 12,000, 31 pass: a `void x`, a parameter that is a function returning an array or a
  function, and a change of a `const` parameter in an array's size, all found where the function is used. 60 right ones are refused, as on `main`: constant negative
  sizes in arrays of variable length, as in gcc, and a second declaration with a tag in a size.
- `tools/ordfuzz.py`: typedefs in eight spellings and prototypes in any order, in files, headers, batches and across the ends of tiles. No difference to clang in 3,200
  compiles, half of them of wrong files.

Both need `S`, a scratch directory with the drivers in directories below it. In instructions over `main`: `sqlite3.c` +0.11%, `shell.c` +0.10%, musl's 1,336 files in one process +0.25%.
