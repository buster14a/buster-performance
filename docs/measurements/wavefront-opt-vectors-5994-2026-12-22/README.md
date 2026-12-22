# GNU C's vectors in the optimizing path (buster#5994), 2026-12-22

What do vector values and operators gain when `buster-wf-opt -O2` compiles them itself, where they kept `-O0`'s code
([buster#6054](https://github.com/buster14a/buster/pull/6054)), and what does a program without a vector pay for it?

## Answer

- **RAD's five programs have 111 functions on `-O0`'s code,** where main has 335. All 111 name a vector builtin
  (`results/rad-fallbacks.txt`).
- **Loops of vector operators take 1/2.6 to 1/18 of main's cycles.** One takes as many as clang's `-O2` code, two 1.3 and 2.0
  times as many. The one on 32-byte vectors takes 7.7 times as many: they stay in memory and are computed in 16-byte pieces.
- **`radbin` runs 0.982 and 0.981 of main's user cycles** in two holds, and 0.985 of its instructions, with the same output in
  all 72 runs.
- **Compiling `sqlite3.c` costs 0.9994 and 0.9990 of main's user cycles** in two holds, and 1.0008 of its instructions. The
  object is the same.

## The final head

A review of `690fc69b` found writes that still fell back, `(v)[i] = x`, and asked for the cost of `-O0` and of RAD. Head is now
buster `2526b0d6`, against the same main, `f28430df`. Each job ran in two holds, with four fresh copies of each driver and 20
interleaved rounds for `sqlite3.c`, 15 for `radbin` at `-O0` and 10 at `-O2` (`scripts/final-head/`, `results/final-head/`):

| Compiling with `buster-wf-opt` | M user cycles, main | head | ratio | second hold | instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c -O0` | 47.72 | 47.88 | 1.0033 | 1.0046 | 1.0000 |
| `sqlite3.c -O2` | 227.45 | 227.35 | 0.9995 | 1.0013 | 1.0008 |
| `radbin_main.c -O0` | 46.75 | 46.81 | 1.0013 | 0.9962 | 1.0000 |
| `radbin_main.c -O2` | 149.05 | 149.19 | 1.0010 | 1.0016 | 1.0066 |

- All ratios are below the gate of 1%. The copies of one driver differ by up to 1.5%, more than any of them. `sqlite3.c -O0`
  is 0.3 to 0.5% above main in both holds with the same number of instructions and the same code in its path, so that is where
  the code lies in memory.
- `radbin_main.c -O2` includes the optimizing of 47 functions that main leaves to `-O0`. The other three jobs' objects are
  main's byte for byte.
- **`buster-wf-cc` and `buster-wf` are byte-identical to main's** (`results/final-head/buster-wf-cc.txt`): no file that they are
  built from changed. So `0C` is the same.
- `radbin`'s object and the loops' are the ones timed below.
- The columns are the job, the arm, its exit status, user cycles, user instructions, user branch mispredicts, kernel cycles and
  a wall time that this host's `perf` 7.2.9 reports as 0.

`scripts/planted-mistakes-lanes.py` has seven more mistakes, in the scan for written lanes, each noticed by `opt_exec/vectors.c`.
`scripts/qualified/` passes vectors between qualified parameters. With buster#6049 merged in, clang, gcc, the optimized code and
`-O0`'s agree in all 16 pairings, `_Generic` on the functions' types included.

## A cost that was found and removed

The first build took 1.0091 of main's instructions and 1.0060 of its cycles on `sqlite3.c`, which has no vector
(`results/compile-cost-before-the-fix.txt`). K-Emit looked at every IR row of every function for a call that passes an argument
aligned to more than 16 bytes. Such a call has a descriptor in the function's constant pool, which few functions have, so
functions without a pool now skip the loop. The count went from 456.36 M instructions to 452.62 M, against main's 452.25 M
(`results/compile-cost-instructions.txt`).

## Measurements

Ryzen 7 9700X, CPU 2, `perf stat`, each hold under the host's lock. Main is buster `f28430df`, head `690fc69b`, both built by
`scripts/build.sh` in a cloud container and copied to the host. Medians over the rounds of each arm, then the mean over the arms.

| | main | head | ratio |
| --- | ---: | ---: | ---: |
| `sqlite3.c`, M user cycles, first hold | 227.4 | 227.26 | 0.9994 |
| the same, second hold | 227.75 | 227.51 | 0.9990 |
| M instructions, both holds | 452.25 | 452.62 | 1.0008 |
| `radbin --rdi raddbg`, M user cycles, first hold | 5,631.8 | 5,530.6 | 0.9820 |
| the same, second hold | 5,638.2 | 5,529.9 | 0.9808 |
| M instructions, first hold | 10,749.1 | 10,584.8 | 0.9847 |

| `scripts/kernels.c`, M user cycles | main | head | clang `-O2` | main / head | head / clang |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0: hash mixing, 32-bit lanes | 1,806 | 311 | 311 | 5.81 | 1.00 |
| 1: dot product, `float` | 880 | 83 | 41 | 10.63 | 2.00 |
| 2: counting equal bytes | 902 | 49 | 37 | 18.48 | 1.30 |
| 3: 32-byte vectors, sum and compare | 837 | 318 | 41 | 2.63 | 7.68 |

- **Compile cost:** four fresh copies of each driver, 20 interleaved rounds a hold, `-O2 --opt-strict`. The copies of one driver
  differ by up to 0.6%.
- **`radbin`:** the two objects linked with 0, 1,040 and 4,112 bytes in front of the code, six interleaved rounds a hold. The
  input is clang's `raddbg` from the same sources. The placements of one build differ by up to 0.5%.
- **Loops:** seven interleaved rounds of 20,000 passes over 16 KiB. The clang column is its baseline x86-64 code too.
- `radbin` and the loops were timed from the builds of main `495924c6` and of the head before it was rebased onto `f28430df`.
  Both pairs of objects are byte-identical to the ones that the final builds make.

## Correctness checks kept here

- `scripts/random-vectors.py` writes a program on vectors, its functions split between two files, and `random-vectors.sh`
  compares clang's build with ours, with one file from `-O0`'s code, and with one from gcc. 540 programs on the head before the
  rebase and 260 on the final one, all with writes through parentheses, none different. gcc's pairings run where gcc agrees with clang: the two order calls among operands differently.
- `scripts/planted-mistakes.py` and `planted-mistakes-alignment.py` change one thing in the compiler or its interpreters, 65 in
  all, and say which of buster's tests notice. Each is noticed.

Columns of the results: arm, exit status, user cycles, user instructions, user branch mispredicts, kernel cycles; `base` is main.
Lines that begin with a count say how many outputs have each hash. `results/sha256.txt` has the drivers, the programs and the
inputs. `scripts/sum.py` makes the first table's numbers.

Session: https://claude.ai/code/session_01TiDLnuhfaKaQo7i45XzXXh
