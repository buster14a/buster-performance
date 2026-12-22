# Thread-local objects in the optimizing path (buster#5994), 2026-12-22

What does it cost to compile and run code from `buster-wf-opt -O2` once functions that name thread-local objects are optimized
([buster#5994](https://github.com/buster14a/buster/issues/5994))?

## Answer

- **Programs without thread-local objects don't change.** `sqlite3.o` and Lua's 34 objects are byte-identical to main's.
- **`radbin` runs in the same time:** 1.000 of main's user cycles and 0.9995 of its instructions, with eight more of its
  functions optimized. Its output is the same in all 36 runs.
- **Compiling `sqlite3.c` costs 1.002 of main's instructions,** and 1.004 and 1.000 of its user cycles in two holds. The four
  copies of one driver differ by up to 1.2% in the first and 0.6% in the second.
- RAD's five programs have 448 functions on `-O0`'s code, where main has 753.

## Measurements

Ryzen 7 9700X, Linux 6.18.50, CPU 2, `perf stat`, each hold under the host's lock. Base is buster `ea3d7a27`, head `5a676006`,
both built by `scripts/build.sh` with clang 23.1.8 in a cloud container and copied to the host. Medians over the rounds of each
arm, then the mean over the arms.

| | main | head | ratio |
| --- | ---: | ---: | ---: |
| `sqlite3.c`, M user cycles, first hold | 227.61 | 228.50 | 1.0039 |
| the same, second hold | 227.75 | 227.81 | 1.0003 |
| M instructions, both holds | 450.59 | 451.61 | 1.0023 |
| M branch mispredicts, first hold | 3.34 | 3.33 | 0.9964 |
| `radbin --rdi raddbg`, M user cycles | 5,654.9 | 5,654.0 | 0.9998 |
| M instructions | 10,884.2 | 10,878.4 | 0.9995 |

- **Compile cost:** four fresh copies of each driver, 20 interleaved rounds a hold, `-O2 --opt-strict`
  (`results/compile-cost-*.txt`).
- **`radbin`:** the two objects linked by GNU ld with 0, 1,040 and 4,112 bytes in front of the code, six interleaved rounds
  (`results/radbin.txt`). The input is clang's `raddbg` from the same sources.

Columns of the results: arm, exit status, user cycles, user instructions, user branch mispredicts, kernel cycles; then how many
outputs have each hash. `results/sha256.txt` has the drivers, the objects and the inputs. `scripts/sum.py` makes the numbers above.

Session: https://claude.ai/code/session_01TiDLnuhfaKaQo7i45XzXXh
