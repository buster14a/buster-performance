# RAD's scalar functions in the optimizing path (buster#5994), 2026-12-22

What does it cost to compile and run code from `buster-wf-opt -O2` once every function that B1 refused for a scalar reason is
optimized ([buster#5994](https://github.com/buster14a/buster/issues/5994))? Those are bit builtins, prefetches, `cpuid`,
`xgetbv`, the 16-byte compare-exchange, empty `asm` statements, packed bit-fields across storage units and locals aligned to
more than 16 bytes.

## Answer

- **RAD's five programs have 335 functions on `-O0`'s code,** where main has 448. All 335 are vector code
  (`results/rad-fallbacks.txt`).
- **`radbin` runs 0.988 of main's instructions** and 0.996 of its user cycles. The placements of one build differ by up to
  0.6%, so the cycles say no more than that it isn't slower. Its output is the same in all 36 runs.
- **Compiling `sqlite3.c` costs 1.002 and 1.003 of main's user cycles** in two holds, and 0.998 of its instructions. The four
  copies of one driver differ by up to 1.1% in the first and 0.6% in the second.
- `sqlite3.o` differs from main's in one function, `countLeadingZeros`, which goes from 83 instructions to 19. Lua's 34 objects,
  `buster-wf-cc` and `buster-wf` are byte-identical to main's.

## The integrated head

buster#6025 and four other pull requests landed before this one could, and buster#6025 brought its own packed bit-fields across
storage units, which replaced this branch's. Main then has 442 functions of RAD on `-O0`'s code, and the merge `ec79bf6b` still
335. Main `b5111f08` against that merge, measured the same way (`results/integrated-*.txt`):

| | main | head | ratio |
| --- | ---: | ---: | ---: |
| `sqlite3.c`, M user cycles, first hold | 227.31 | 227.23 | 0.9997 |
| the same, second hold | 227.55 | 227.84 | 1.0013 |
| M instructions, both holds | 453.01 | 452.20 | 0.9982 |
| `radbin --rdi raddbg`, M user cycles | 5,652.8 | 5,629.8 | 0.9959 |
| M instructions | 10,878.3 | 10,751.0 | 0.9883 |

Both `radbin` programs are byte-identical to the ones below. The rest of this page is from before that merge.

## Measurements

Ryzen 7 9700X, CPU 2, `perf stat`, each hold under the host's lock. Main is buster `98232e6a`, head `65323864`, both built by
`scripts/build.sh` in a cloud container and copied to the host. The drivers were timed before those commits existed, from the
same sources: both commits build the same bytes. Medians over the rounds of each arm, then the mean over the arms.

| | main | head | ratio |
| --- | ---: | ---: | ---: |
| `sqlite3.c`, M user cycles, first hold | 227.85 | 228.26 | 1.0018 |
| the same, second hold | 227.38 | 227.96 | 1.0025 |
| M instructions, both holds | 452.39 | 451.63 | 0.9983 |
| M branch mispredicts, first hold | 3.33 | 3.33 | 1.0024 |
| `radbin --rdi raddbg`, M user cycles | 5,651.3 | 5,630.8 | 0.9964 |
| M instructions | 10,878.2 | 10,751.0 | 0.9883 |

- **Compile cost:** four fresh copies of each driver, 20 interleaved rounds a hold, `-O2 --opt-strict`
  (`results/compile-cost-*.txt`). The two hashes are main's object and head's.
- **`radbin`:** the two objects linked by GNU ld with 0, 1,040 and 4,112 bytes in front of the code, six interleaved rounds
  (`results/radbin.txt`). The input is clang's `raddbg` from the same sources.

Columns of the results: arm, exit status, user cycles, user instructions, user branch mispredicts, kernel cycles; `base` is main.
Lines that begin with a count say how many outputs have each hash. `results/sha256.txt` has the drivers, the objects and the
inputs. `scripts/sum.py` makes the numbers above, and `scripts/rad-fallbacks.sh` the counts of RAD's functions.

Session: https://claude.ai/code/session_01TiDLnuhfaKaQo7i45XzXXh
