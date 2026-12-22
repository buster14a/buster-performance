# Vector casts, `++` on vectors and 16-byte lanes in the wavefront compiler (buster#6038)

`main` at `2f5b6519` against the change at `1d3be913`, `buster-wf-cc`, on the Ryzen 7 9700X, 2026-12-22. `gate.sh` is the
run: the standard eight pads, 13 rounds, two runs in a row and four fresh copies of each arm, one lock hold for each input.

| After-itself time, head / main | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 0.9922 | 0.9929 | 1.0005 | 1.0007 | 1.0100 | 1.0008 | 0.9997 | 0.9996 | 0.9996 |
| `shell.c` | 0.9921 | 0.9978 | 1.0013 | 0.9963 | 0.9983 | 1.0002 | 1.0002 | 0.9997 | 0.9982 |

One of the four head copies at `sqlite3.c`'s p2112 read 1.045 and the other three 0.997 to 0.999.

| Counts at p0 | instructions, main | instructions, head | ratio | mispredicts, main | mispredicts, head |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 103,902,990 | 103,912,060 | 1.0001 | 663,669 | 659,044 |
| `shell.c` | 35,990,985 | 35,993,924 | 1.0001 | 216,017 | 215,452 |

Both objects are byte for byte the same.

Checks of the values, run in a cloud container with clang 23.1.8 and gcc 13.3:

- `cast_matrix.py` writes every cast between a vector and an integer of its size by the place of the operand and the use of
  the result. `main` differed from clang and gcc on 516 of 1,165 lines, the change on none.
- `incdec_matrix.py` writes `++` and `--` on 19 vector types, compared with gcc: 4,770 lines, none different.
- `cast_fuzz.py SEED` writes 250 random expressions and `cast_fuzz.sh DRIVER SEED` compares them with clang. For seeds 1 to
  160, 48 programs had 1 to 3 differences each, all from one bug of `main` in `__int128` operators (buster#5852). A
  scratch build without that bug differed on none of the 40,000.
- `mutants.py` plants 13 mistakes in the change. The value fixtures catch each.
