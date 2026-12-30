# Null pointer constants, missing operands and a constant behind a cast: the time of buster#7000 (2026-12-30)

`wf_bench --sweep` on the 9700X, eight placements, each head over its base. Averages, and the slowest placement of all cells.

| head | base | driver | sqlite3 | shell | lua33 | musl1336 | ctest220 | slowest |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **`2439ec745`**, the last | `733266c7c` | `buster-cc` | 1.0007 | 0.9991 | 1.0045 | 1.0016 | 1.0062 | 1.0094 |
| **`2439ec745`** | `733266c7c` | `buster-opt` | 0.9996 | 0.9995 | 1.0013 | 1.0037 | 1.0008 | 1.0067 |
| **`2439ec745`** | **`ef7f31cd4`**, with a shim at p528 | `buster-opt` | 1.0010 | 1.0021 | 1.0018 | 1.0048 | 1.0022 | 1.0096 |
| **`2439ec745`** | `ef7f31cd4` | `buster-cxx` | headers: 1.0018 | | | | | 1.0094 |
| `fdc3ae8c7` | `ef7f31cd4` | `buster-cc` | 1.0003 | 1.0010 | 1.0026 | 1.0024 | 1.0040 | 1.0078 |
| `fdc3ae8c7` | `733266c7c` | `buster-opt` | 1.0000 | 1.0000 | 1.0026 | 1.0034 | 1.0022 | 1.0081 |

**Why two bases.** `main` was `ef7f31cd4`, with buster#6988, a change of `buster-opt` alone. That `buster-opt` has one function at the same place at two paddings (`wf_warp_inactive_if` at
p0 and p528), and then no sweep can be built. The first sweep of `buster-opt` took the commit before it, `733266c7c`, so it has #6988 in it as well. The second, `sweep-opt-over-ef7f31cd4/`, is
over the real base: `shimsweep.sh` puts the same 64 bytes into the front end's warm section of both sides at p528, in two commits that no branch has. The seven other paddings are the programs
as they are. For `buster-cc` the two bases are the same program, byte for byte at each of the eight paddings (compare the manifests).

**The earlier heads** (`before/`, reports only) were over the gate, and why:

- `r-f1.txt`, `r-f1o.txt`: c-testsuite 1.12 with `buster-cc`, `shell.c` 1.04 with `buster-opt`. Each folded `a || b ? -1 : 1` asked the evaluator of constant expressions, and one file has
  512 of them. A note per function of `buster-opt` made the exact reader check whole functions; it is per statement now.
- `r-f2.txt`: two placements of Lua at 1.0107 and 1.0108.

**Generators**, against clang 23, with the drivers' directory below `$S`:

- `icefuzz.py DRIVERS SEED N`: zeros made of several folded conditions, with as few parentheses as C allows, converted to a pointer in blocks, initializers, arms and expanded functions
  (`NOCALL=1` leaves out arguments of direct calls, which aren't checked yet, buster#6492). 360,000 with the last head: no difference. `main`: 1,714 in 20,000.
- `zerofuzz.py`: constants of every other form as pointers. `condfuzz.py`: the values of conditions in expanded functions, with `--opt-verify`; it found nothing in 60,000 functions, and
  the wrong value that buster#7000 fixes in 11 of 1,500 units on `main`.
