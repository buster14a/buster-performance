# C compile time with quiet precedence warnings on tape

Compiling 1,337 musl translation units with `--tape -c -w` took 18.04% less wall time on a Ryzen 7 9700X. The compiler kept 171 additional files on tape, including 148 in `src/math`. For these files, the previous compiler restarted compilation in the full pipeline to diagnose a suppressed warning. [Compiler PR #4062](https://github.com/buster14a/buster/pull/4062)

| Source set | Files | Baseline wall time | Candidate wall time | Wall change | User cycles change |
|---|---:|---:|---:|---:|---:|
| [musl with warnings suppressed](musl.log.gz) | 1,337 | 1,165.630 ms | 955.352 ms | −18.04% | −25.38% |
| [Lua with warnings enabled](lua.log.gz) | 34 | 41.557 ms | 41.310 ms | −0.59% | −0.02% |

## Reproducing the timings

The December 3, 2026 run used Buster base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `df2ca81f1f72812ee89a194bf746a607d7420960`. Both compilers were built with Clang 23.1.4 in Release configuration with `BUSTER_DEBUG_INFO=0` and `BUSTER_HOST_ARCH=znver5`.

The musl set includes every file matching `libc/musl/src/*/*.c` in the frozen `preprocessor-391e729af658` corpus. Paths in the musl log are relative to that corpus root. Each compiler invocation used its pinned target predefines and include paths with `--target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700`. The control used every `src/*.c` in Lua 5.4.8, compiled as GNU17 with warnings enabled and `-DLUA_USE_JUMPTABLE=1`. Each raw log contains the arguments for every translation unit.

Buster's `time-runs` ran on CPU 2 under the exclusive host lock. It launched a new compiler process per source and interleaved three executable copies per build. The musl run used one warm-up and five measured rounds. Lua used two warm-ups and nine measured rounds. For each round and copy, the table sums compile times across all source files, including startup, any fallback, and writing the object. It reports the median of those 15 or 27 totals. Linking was outside the measured interval. Both logs report zero failed processes.

To recalculate the table from this directory, run the archived summation script.

```sh
python3 ../tape-header-macros-2026-12-03/totals.py musl.log.gz lua.log.gz
```

## Generated objects and execution checks

All 1,337 musl files compiled with both builds. Tape completed 1,063 on the base revision and 1,234 on the candidate. All 1,166 files that followed the same path in both builds had byte-identical objects. The 171 newly accepted files also stayed on tape under `-g`. Each debug object passed `llvm-dwarfdump --verify`. [Per-file path and object comparison](objects.tsv.gz)

We linked the musl math objects into separate executables for the baseline, tape candidate, and Clang 23.1.4 with `-ffp-contract=off`. We exercised 105 newly accepted public math functions with 320 deterministic inputs per function. Inputs covered signed zero, subnormals, infinities, NaNs, boundaries, and a mix of finite values and pseudorandom bit patterns. The candidate matched Clang on all 33,600 returned values, comparing hexadecimal floating-point representations and treating NaNs as equivalent. Fifteen functions differed from the default baseline on some inputs. The full pipeline emitted fused multiply-add instructions in functions such as `exp`, while tape used separate multiply and add instructions.

The baseline and candidate also matched reference values for 65,536 musl 48-bit pseudorandom state transitions and 262,144 network byte-order conversions apiece. In 45 driver checks, exit status and diagnostic text matched with default warnings, `-w`, `-Werror`, and both orderings of the last two flags.
