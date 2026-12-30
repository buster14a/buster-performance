# Null pointer constants, missing operands and a constant behind a cast: the time of buster#7000 (2026-12-30)

`wf_bench --sweep` on the 9700X, eight placements, each head over its base. Averages, and the slowest placement of all cells.

| head | base | driver | sqlite3 | shell | lua33 | musl1336 | ctest220 | slowest |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| **`e841bd100`**, the last, `last-cc/` | `5314f69e8` | `buster-cc` | 0.9974 | 0.9972 | 0.9965 | 0.9913 | 0.9918 | 1.0016 |
| **`e841bd100`**, `last-cc/`, the RAD programs | `5314f69e8` | `buster-cc` | raddbg: 1.0023 | radbin: 1.0016 | lnk: 1.0056 | | | 1.0092 |
| **`e841bd100`**, `last-opt/` | `5314f69e8` | `buster-opt` | 1.0012 | 1.0019 | 1.0000 | 0.9985 | 1.0012 | 1.0070 |
| **`e841bd100`**, `last-cxx/` | `5314f69e8` | `buster-cxx` | headers: 1.0008 | | | | | 1.0038 |
| `1a24690d5`, `1a24690d5-cc/` | `f821eb1cf` | `buster-cc` | 0.9963 | 0.9999 | 0.9948 | 0.9933 | 0.9922 | 1.0064 |
| `1a24690d5`, `1a24690d5-cc/`, the RAD programs | `f821eb1cf` | `buster-cc` | raddbg: 1.0009 | radbin: 1.0006 | lnk: 1.0033 | | | 1.0064 |
| `1a24690d5`, `1a24690d5-opt/` | `f821eb1cf` | `buster-opt` | 0.9997 | 1.0013 | 1.0009 | 0.9990 | 1.0002 | 1.0076 |
| `1a24690d5`, `1a24690d5-cxx/` | `f821eb1cf` | `buster-cxx` | headers: 1.0011 | | | | | 1.0046 |
| `c5788b5e3`, `c5788b5e3-cc/` | `9a3377c2f` | `buster-cc` | 0.9977 | 0.9946 | 0.9964 | 0.9913 | 0.9958 | 1.0047 |
| `c5788b5e3`, `c5788b5e3-opt/` | `9a3377c2f` | `buster-opt` | 0.9998 | 1.0020 | 0.9974 | 0.9980 | 0.9993 | 1.0062 |
| `c5788b5e3`, `c5788b5e3-cxx/` | `9a3377c2f` | `buster-cxx` | headers: 0.9991 | | | | | 1.0037 |
| `2439ec745` | `733266c7c` | `buster-cc` | 1.0007 | 0.9991 | 1.0045 | 1.0016 | 1.0062 | 1.0094 |
| **`2439ec745`** | `733266c7c` | `buster-opt` | 0.9996 | 0.9995 | 1.0013 | 1.0037 | 1.0008 | 1.0067 |
| **`2439ec745`** | **`ef7f31cd4`**, with a shim at p528 | `buster-opt` | 1.0010 | 1.0021 | 1.0018 | 1.0048 | 1.0022 | 1.0096 |
| **`2439ec745`** | `ef7f31cd4` | `buster-cxx` | headers: 1.0018 | | | | | 1.0094 |
| `fdc3ae8c7` | `ef7f31cd4` | `buster-cc` | 1.0003 | 1.0010 | 1.0026 | 1.0024 | 1.0040 | 1.0078 |
| `fdc3ae8c7` | `733266c7c` | `buster-opt` | 1.0000 | 1.0000 | 1.0026 | 1.0034 | 1.0022 | 1.0081 |

**The join with buster#6997 and buster#7001.** `buster-cc` has a file of its own layout since #6997, by line numbers. That of `main` was made before #7001 and is a little stale at `9a3377c2f`, the
head's is new: that explains why the head reads faster than its base there. The reports of the heads on the way are in `before/`, two of them over the gate:

| head | base | driver | means | slowest | what changed then |
| --- | --- | --- | --- | ---: | --- |
| `57dd5a837` | `0c50033cd` | `buster-cc` | 1.0009 to 1.0056, ctest220 1.0099 | **1.0140** | the look at a condition takes half the instructions |
| `d5f639b00` | `0c50033cd` | `buster-cc` | 1.0012 to 1.0062, ctest220 1.0098 | **1.0135** | that had moved nothing: the head's own `cc.layout` and `cc.order` |
| `a38afcb67` | `0c50033cd` | `buster-cc` | 0.9990 to 1.0041 | 1.0085 | |
| `57dd5a837` | `0c50033cd`, a shim at p2640 | `buster-opt` | 0.9982 to 1.0006 | 1.0083 | |
| `a38afcb67` | `0c50033cd` | `buster-opt` | 0.9994 to 1.0017 | **1.0107**, musl at p1584 | 0.01% more instructions; one store per statement had moved B1's hot code, and is gone |
| `57dd5a837`, `a38afcb67` | `0c50033cd` | `buster-cxx` | 1.0013, 1.0000 | 1.0038, 1.0072 | |

**`last-cc/` and `last-cxx/`** name the head `c30397954`. `e841bd100` changes only `opt/b1_sink.c` and a fixture, and the sixteen drivers that `wf_bench --sweep build` makes from it for each of the two are byte for byte the same as the ones that ran. `buster-opt` ran again.

**The RAD programs** weren't timed before `a673367db` (`before/a673367db-cc.txt`): raddbg 1.0115, radbin 1.0156, lnk 1.0225, slowest 1.0249, while the five others were within the gate. Their
`push_array` has `Max(8, _Alignof(T))`, whose four operands made the look at the condition ask the evaluator, 400 to 800 times in a unit. It knows sizes of types since `1a24690d5`, and of their 1.4
to 2.4% more instructions 0.3 to 0.5% are left.

**Objects:** all 3,188 of the corpora, `radbin`, Lua and speedtest1.c among them, are the same from `e841bd100` and `5314f69e8`, as they were from `c5788b5e3` and `9a3377c2f`, with both drivers.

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
- `pendfuzz.py CC OPT SEED N`: folded conditions inside of indexes, arguments and operands that wait. It found the crash of the merge with #6997 in 208 of 4,000 functions; the last head has none in
  16,000, and 48,000 on the way.
- `sizecond.py CC OPT`: sizes and alignments of 30 types and operands in 13 conditions. 1,612 functions, none wrong.
- `zerofuzz.py`: constants of every other form as pointers. `condfuzz.py`: the values of conditions in expanded functions, with `--opt-verify`; it found nothing in 60,000 functions, and
  the wrong value that buster#7000 fixes in 11 of 1,500 units on `main`.
