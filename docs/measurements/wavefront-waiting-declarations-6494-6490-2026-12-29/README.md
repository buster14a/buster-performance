# Declarations that waited to be read (buster#6494, #6490; PR 6986)

2026-12-29. Head 3fa4c0d39 over main 3204fc704.

- `sweep-cc/`, `sweep-opt/`: `wf_bench --sweep` on the Ryzen 7 9700X, both drivers, after the review. Within the 1% gate: the slowest placement reads 1.0069 for
  `buster-cc` (five corpora) and 1.0074 for `buster-opt -O2` (`sqlite3.c`, `shell.c`). `raw*.tar.xz` have the samples; `results.sha256` is of the archive that
  came from the machine.
- `tools/`: the generators, each compared with clang declaration by declaration. They need `S`, a scratch directory with the drivers in directories below it.

| Script | What it makes | Result on this head |
| --- | --- | --- |
| `bodyfuzz.py` | bodies of structures and unions, right and wrong, used and not | agrees with clang on all of 28,000 |
| `protofuzz.py` | prototypes and definitions with arrays among their parameters | of 2,149 wrong ones of 4,000, 21 pass (1,190 of 2,228 on `main` with another seed), all without an array and called by nothing; refused beside clang are constant negative sizes in arrays of variable length, as gcc does, and a second prototype with a tag in a size, as on `main` |
| `ownfuzz.py` | files with one wrong declaration among headers, macros, conditionals and long tables | always found, 200 of 200 on the last run |
| `limits.py`, `limits2.py` | unused and used declarations with something unsupported | what `main` compiles and clang accepts still compiles, 964 units |
| `limspec.py` | an unsupported name in a reading that is taken back, and a wrong declaration behind it | always refused, 1,680 units |

What it costs, in instructions over `main`: `sqlite3.c` +0.13%, `shell.c` -0.01%, musl's 1,336 files in one process +0.27%. An earlier version looked at every
body in a header, too, and cost 3.2% on musl.
