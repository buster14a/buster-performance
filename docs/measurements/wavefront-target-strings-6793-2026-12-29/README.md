# Which target("...") strings return a vector in %ymm0 or %zmm0 (buster#6793)

`g.py` gives functions that return 32- and 64-byte vectors every feature and CPU name of LLVM 23 (`names`, from
`llc -march=x86-64 -mattr=help`, and `clang --print-supported-cpus`), alone, negated and combined, on one or two attributes or
declarations, and compares clang 23 with buster's drivers by the registers in the code. For buster#6928 at 26895e0ae with
`-march=x86-64`: 233 of 3,456 functions differ in each driver.
