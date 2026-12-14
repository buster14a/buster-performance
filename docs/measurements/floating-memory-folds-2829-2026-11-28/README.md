# Floating memory operands on the Ryzen 7 9700X

[Compiler issue 2829](https://github.com/buster14a/buster/issues/2829) asks for both the instruction throughput limit and the end-to-end result on compiled code. This record uses the issue's standalone source programs on Benchpress and the 25 kernels from the [November 23 vectorizer corpus](https://github.com/buster14a/buster-performance/tree/8d4254292/docs/measurements/tier1-vectorize-default-2743-2026-11-23/src).

## Instruction throughput

The two standalone programs were compiled with Clang 23 at `-O2` for each output target. Their fixed inline assembly executes on the same Ryzen 7 9700X in both builds, including the VEX instructions in the x86-64 harness. Three separately locked runs were pinned to CPU 2. The table gives the median cycles per converted or updated element from `perf stat -e cycles:u,instructions:u`. SAXPY touched 204,800,000 elements per run. The conversion test executed 1,073,741,824 conversions per run.

| Standalone mode | znver5 | x86-64 |
| --- | ---: | ---: |
| SAXPY, mode 0 | 1.0704 | 1.0704 |
| SAXPY, unrolled memory-operand mode 5 | 1.0084 | 1.0084 |
| Conversion, legacy register input with zeroing | 1.0002 | 1.0002 |
| Conversion, legacy memory input with zeroing | 0.5002 | 0.5002 |
| Conversion, VEX memory input with independent merge source | 0.5002 | 0.5002 |

The source, raw counters and program output for all 30 runs are in `bodies/`.

## Compiled corpus

Parent `eb2ca3222` and [PR 3645](https://github.com/buster14a/buster/pull/3645) at `7c8e584bc8aba1158f7146d4c6199812d4d2ba68` compiled the same C with strict Tier 1, code certification and explicit `-ffp-contract=on`. The eight objects span the parent and candidate at x86-64 and znver5 with default passes and opt-in unrolling. The candidate's znver5 SAXPY has a packed `vfmadd231ps` memory operand. The eight objects gave the same three-call output digest as the corresponding Clang 23 `-O2 -ffp-contract=on` object on all 25 kernels, for 200 checked rows. The `*.verify` files retain the cloud host's initial correctness run. Their timing columns are zero by design. `objects.sha256` identifies the objects sent to Benchpress.

`suite.c` uses the original corpus, initialization, output digest and timing loop. Its suite mode reads a pinned group of user-cycle and retired-instruction counters around each kernel's timed repetitions. A run requires a continuously scheduled counter group and all 25 Clang digests. `run.sh` measures four text placements in alternating pairs. Compiled-program timing remains pending in this revision.
