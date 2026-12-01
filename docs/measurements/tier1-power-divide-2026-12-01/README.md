# Tier 1 power-of-two division and packed shifts

Buster now vectorizes 32-bit and 64-bit integer division and remainder when it can prove that the divisor has power-of-two magnitude of at least two. A count known at compile time selects an immediate packed shift on targets that support it. Signed division rounds toward zero, including for negative divisors.

## Measurement

The baseline is Buster `88a5da41e` and the measured candidate is `57926d54e`. Both are Release builds made with Clang 23.1.4, `BUSTER_HOST_ARCH=znver5` and `BUSTER_DEBUG_INFO=0`. Runs used CPU 2 on the project's Ryzen 7 9700X under its exclusive benchmark lock. [Measured source change](https://github.com/buster14a/buster/commit/57926d54e612ee104c9a0b9da26c8b760eb5eaf1) · [Tested source hashes](9700x/source-sha256.txt)

Both compilers built the same C with `--tier1 --tier1-strict --verify` and the target shown. Each executable contains both generated objects and an independent Clang `-O2` reference. Each timed observation processes 16,777,216 elements by repeated calls. Each size has one discarded warmup and 11 paired observations per link order. The order of execution alternates within pairs. A second executable reverses the order of the objects in the binary.

The tables report the median baseline time divided by the candidate time within each of the 22 pairs. A factor above 1 is faster. The two link orders have equal weight. The 1,048,576-element case uses 8 MiB of input and output combined for 32-bit data, or 16 MiB for 64-bit data. Timings cover generated code execution.

## Array loops

At 2,048 elements per call, the same source produced these speedups on three compilation targets, all executed on the 9700X. “Local” means the C code stores the divisor in a local variable whose value becomes visible after SSA promotion.

| C loop | Zen 5 | Generic x86-64 | x86-64-v3 |
|---|---:|---:|---:|
| Unsigned 32-bit / 16 | 1.02× | 3.42× | 0.99× |
| Signed 32-bit / 16 | 1.03× | 4.61× | 0.95× |
| Signed 32-bit % 16 | 0.97× | 3.90× | 1.00× |
| Unsigned 32-bit % 64 | 0.98× | 1.02× | 1.02× |
| Signed 64-bit / −8 | 37.16× | 0.99× | 1.01× |
| Unsigned 64-bit % 2⁴⁰ | 1.03× | 1.00× | 1.01× |
| Unsigned 32-bit / 7 (control) | 1.00× | 1.00× | 1.00× |
| Unsigned 32-bit left shift by 5 | 1.02× | 3.44× | 0.97× |
| Signed 32-bit / local 16 | 17.75× | 4.93× | 9.01× |
| Unsigned 64-bit % local 2⁴⁰ | 36.52× | 12.73× | 22.68× |

The three newly vectorized Zen 5 loops show how the gain changes with array size. “Before” and “after” are nanoseconds per element at 2,048 elements.

| C loop | 8 elements | 2,048 elements | 1,048,576 elements | Before | After |
|---|---:|---:|---:|---:|---:|
| Signed 64-bit / −8 | 7.18× | 37.16× | 15.37× | 1.736 | 0.047 |
| Signed 32-bit / local 16 | 0.80× | 17.75× | 5.93× | 0.304 | 0.017 |
| Unsigned 64-bit % local 2⁴⁰ | 5.60× | 36.52× | 11.43× | 1.263 | 0.035 |

At eight elements the 32-bit local-divisor loop takes the scalar path after a new vector-length check. It took 2.75 ns per call before and 3.43 ns after. Zen 5 previously emitted scalar shifts for this division. It used scalar integer divide instructions for the 64-bit negative divisor and local modulus. The new vector loops use packed shifts and arithmetic for signed division, and a packed AND for unsigned remainder.

The vectorizer admitted znver5 6 → 9, x86-64 2 → 8, x86-64-v3 6 → 8 loops out of ten. Packed arithmetic right shift of 64-bit elements requires AVX-512, so the signed 64-bit division loop uses the scalar path at x86-64 and x86-64-v3. Both compilers compiled all ten kernels with zero Tier 1 fallbacks. [Zen 5 disassembly](9700x/zen5-assembly.txt)

## Existing workloads

Four existing image kernels used the array-loop campaign’s original sources and its independent Clang harness. The Ryzen ran 11 alternating before/after pairs on CPU 2 after one discarded warmup, with 32,768 calls per observation. Both versions matched the Clang reference digest for every sample. [Original kernel and harness sources](../tier1-loop-vectorizer-2743-2026-11-14/src/) · [Raw image measurements](9700x/existing-images.tsv)

| Image kernel | Before, ns/element | After, ns/element | Median paired speedup |
|---|---:|---:|---:|
| `scale_u8` | 0.0240 | 0.0156 | 1.538× |
| `blend_u8` | 0.0247 | 0.0248 | 0.999× |
| `stencil3_u8` | 0.0338 | 0.0343 | 0.982× |
| `rgb_to_gray` | 0.0574 | 0.0573 | 1.001× |

SQLite speedtest1 passed its verification hash and five Lua 5.4.8 scripts matched Clang’s output. At both the default target and Zen 5, the four pairs of before/after executables had byte-identical `.text` sections. The application harness took five timings per build after one warmup. [Machine-code hashes](9700x/application-code.txt) · [Baseline application report](9700x/corpus-before.log) · [Candidate application report](9700x/corpus-release.log)

## Compile time and correctness

Whole-process single-lane `--tier1 -march=znver5` compile time was measured separately with `measure-compile --runs 9 --reference BASELINE`.

| Translation unit | Baseline wall median | Candidate wall median | Baseline / candidate user instructions |
|---|---:|---:|---:|
| Lua `lvm.c` | 24.250 ms | 24.177 ms | 291.7 M / 291.7 M |
| SQLite `sqlite3.c` | 702.322 ms | 710.742 ms | 6959.0 M / 6959.0 M |

The driver’s vectorizer fixture matched Clang on x86-64, x86-64-v2, x86-64-v3, x86-64-v4 and znver5. The vectorizer, unroller, selector, emitter, masks, pipeline cross-check and Tier 0 suites passed. [Suite and native results](9700x/checks.txt) · [Lua compile-time samples](9700x/compile-lua.log) · [SQLite compile-time samples](9700x/compile-sqlite.log)

PR head `05d4072a3` combines these changes with the equality-exit loop optimization from `main`. Its vectorizer passed 2,725 checks and the combined native fixture matched Clang on all five targets. The ten benchmark functions produced byte-identical machine code to the measured candidate at znver5, x86-64 and x86-64-v3. [Pull request](https://github.com/buster14a/buster/pull/3920) · [Integration results](9700x/pr-integration.txt)

## Reproduction

Build both checkouts with the same pinned toolchain. On benchpress, set `EXCLUSIVE_OWNER`, `EXCLUSIVE_TITLE` and `EXCLUSIVE_LINK` for the session, and put that Clang first on `PATH`. Run the following from this record directory, replacing the compiler paths with their absolute paths.

```bash
for target in znver5 x86-64 x86-64-v3; do
    ./run.sh /absolute/path/to/baseline/compiler /absolute/path/to/candidate/compiler "$target" "results/$target"
done
```

The raw timing columns are round, position within pair, version, kernel, elements per call, calls and elapsed nanoseconds. The harness compares the entire output with Clang before accepting a timed sample. Its untimed cases check lengths 0 through 65, signed extremes, values around powers of two, identical buffers, disjoint buffers and overlap in both directions. [Kernel sources](kernels.c) · [Timing and correctness harness](bench.c) · [Runner](run.sh) · [Medians by target, size and link order](9700x/medians.tsv)
