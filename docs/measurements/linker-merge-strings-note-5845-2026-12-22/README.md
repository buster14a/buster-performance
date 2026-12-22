# `buster-ld --merge-strings` note: links that don't ask for merging (buster#5845, 22 December 2026)

Gate for [buster#5923](https://github.com/buster14a/buster/pull/5923): links without `--merge-strings` within 1% of
main, timed with `buster-ld` binaries on the Ryzen 7 9700X under its lock.

## Final heads

Main `ebea2cba78c75e3e20d5e8b43b171f3e11702d89` against `2bb03d217316dfcd985a2b79761d47e40e36416a`. The PR's later head
`a8d6d91e0` changes only `tests/foreign/daemon.c`. Whole processes, over warm outputs, a shuffled order each round;
each build at 8 placements of its code and literals (`scripts/final.sh`; placement 0 is the shipped binary). Intervals
are 95% bootstraps over rounds and placements (`results/final/summary.txt`).

| Input | Lanes | Main, us | Head, us | Head / main |
| --- | --- | ---: | ---: | ---: |
| hello, PIE | 1, CPU 2 | 376.6 | 375.5 | 0.997 [0.995, 1.000] |
| hello, PIE | default | 909.4 | 903.9 | 0.994 [0.988, 1.000] |
| 513 C objects, PIE | 1, CPU 2 | 5539.0 | 4930.6 | 0.890 [0.883, 0.896] |
| 513 C objects, PIE | default | 4664.6 | 4515.3 | 0.968 [0.963, 0.973] |
| 513 C objects, position-dependent | 1, CPU 2 | 5366.9 | 4738.6 | 0.883 [0.873, 0.892] |
| 513 C objects, position-dependent | default | 4746.5 | 4534.3 | 0.955 [0.948, 0.962] |
| 513 C objects, PIE, `-g` | 1, CPU 2 | 7954.3 | 7349.4 | 0.924 [0.919, 0.929] |
| 513 C objects, PIE, `-g` | default | 6100.7 | 5945.3 | 0.975 [0.969, 0.982] |

With `--merge-strings`, whose pool is refused, the 513-object PIE on one lane went from 6977.1 to 4948.3 us (shipped
placement). No link failed. The outputs are the same bytes for both builds and run alike (`results/final/*.outputs`).

## The first version failed the gate

`44ca51d37` against `c03ccb09c`, before `runtime_linker_name` changed (`results/first`): one lane read 1.023 (PIE),
1.027 (position-dependent) and 1.016 (`-g`) at 8 placements of the code alone, with fewer instructions.

- `swap.txt`: not the output file each build writes to.
- `symbols-32.txt`: the added cycles are in `__strlen_evex512` (+23%) and its caller. `runtime_linker_name` ran strlen
  on 23 constant names for every symbol, and glibc's strlen takes a slower path near a page's end.
- `rodata.tsv`: with `.rodata` alone shifted, the head took 5.47 to 5.49 ms at the seven other positions, against main's
  5.53 to 5.69. The note's text had moved the names; main at a shift of 64 bytes is slow the same way.

The final head compares the names' lengths from a column, which is also where its gain comes from.

## Reproducing

`scripts/gen.py` writes the program, `inputs.sh` compiles it, `lists.py` and `lists2.py` write the lists, `hold.sh` is
one hold and `analyze2.py` the table. `linkbench.c` is buster#5842's. The TSVs keep name, round, wall, user and system
microseconds (`first`: name, round, wall).
