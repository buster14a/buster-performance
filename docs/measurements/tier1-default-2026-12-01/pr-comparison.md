# Tier 1 pull request comparison

Buster PR 3896 eliminates repeated scans of a caller’s dependency list while building inline summaries. It defers allocations for functions that have no internal callee or candidate loop. The compiler also selects each function’s own SIMD target when a lane prepares an inline summary. Both builds below already vectorize eligible loops by default. [Compiler PR](https://github.com/buster14a/buster/pull/3896) · [Base 33996a14e](https://github.com/buster14a/buster/commit/33996a14e2fe36821bc7cd9e8d9ebb2423eeee87) · [Measured revision 013c661da](https://github.com/buster14a/buster/commit/013c661da7d0aaa5f03b1f66e8e7ada592cd55b5)

## Compilation

The table gives median elapsed time over three alternating base/head pairs after a warm-up pair. The last column divides the base’s retired instructions by the head’s. Both Release compilers ran on the same Ryzen 7 9700X with the project’s exclusive lock. The single-lane runs used CPU 2. Eight-lane runs used one thread on each physical core. The registry source has one function that calls each helper once before its definition. [Wall times and hardware counters](pr-compiles.tsv)

| Input | Lanes | Base, ms | PR, ms | Speedup | Retired instruction ratio |
| --- | ---: | ---: | ---: | ---: | ---: |
| Registry, 6,000 helpers | 1 | 50.29 | 45.80 | 1.10× | 1.94× |
| Registry, 48,000 helpers | 1 | 1,525.47 | 722.73 | 2.11× | 8.52× |
| Registry, 48,000 helpers | 8 | 604.39 | 604.66 | 1.00× | 1.13× |
| SQLite 3.53.2 | 1 | 758.16 | 748.01 | 1.01× | 1.00× |

Each of these four comparisons emitted byte-identical objects. The frozen 25-kernel array-suite objects also matched at both `-march=znver5` and portable `-march=x86-64`. The 4.84× generated-code speedup in the original experiment used the earlier baseline `a847fd0e6`. [Original experiment](README.md#original-experiment-against-a847fd0e6)

## Correctness

On the base, strict Tier 1 compilation at one lane failed to emit a baseline x86-64 callee reached from an AVX-512 caller. The PR compiled all four functions with verification enabled and emitted identical objects at one and eight lanes. The IR inline, vectorization, Tier 1 pipeline and 48 native generated-program comparisons passed. The full driver suite passed all 274,370 checks. [Compiler reports, output hashes and verification](pr-verification.txt)

## Reproduction

Build both revisions with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release` and the pinned Clang 23.1.4. Use the same `compiler-base`, `compiler-head`, `clock-run.c`, `lock.sh`, `CLANG` and `SQLITE_DIR` directory layout as in the original record. Copy the original frozen kernel source and header to `inputs/`. The following commands generate the registry inputs, time compilation and verify object equality. [Benchmark script](pr-compiles.sh) · [Source generator](measure.py)

```sh
python3 - <<'PYGEN'
from pathlib import Path
from measure import generate_registry
for n in (6000, 24000, 48000):
    generate_registry(n, Path(f"inputs/register{n}.c"))
PYGEN
bash pr-compiles.sh
```
