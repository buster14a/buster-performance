# Tier 1 equality-terminated loops and switch compilation

The Ryzen 7 9700X ran two Release builds of Buster with the default Tier 1 passes. The baseline was `afa8c986754ca747fa083415cfc31743a6497079`. The candidate vectorizes unit-step loops that stop on equality and indexes predecessor values when matching a switch result at a join. Both compilers were built with the project's pinned Clang 23.1.4, `BUSTER_HOST_ARCH=znver5` and `BUSTER_DEBUG_INFO=0`. [Measured changes](https://github.com/buster14a/buster/compare/afa8c986754ca747fa083415cfc31743a6497079...e4219c777122c6d80574ce6730dd9b1935f902f7)

| Workload | Baseline median (ms) | Candidate median (ms) | Speedup |
| --- | ---: | ---: | ---: |
| Run byte copy | 163.529 | 2.853 | 57.32× |
| Run 32-bit array addition | 40.216 | 3.276 | 12.28× |
| Run 32-bit fill | 38.068 | 2.759 | 13.80× |
| Run byte sum | 148.886 | 17.362 | 8.58× |
| Compile 1,024-case switch | 2.867 | 2.809 | 1.02× |
| Compile 4,096-case switch | 8.330 | 6.884 | 1.21× |
| Compile 16,384-case switch | 50.229 | 21.509 | 2.34× |
| Compile 65,536-case switch | 550.703 | 102.214 | 5.39× |
| Compile SQLite 3.53.2 | 575.149 | 574.281 | 1.00× |

Buster's `time-runs` interleaved the builds on CPU 2 under the benchmark host's exclusive lock. Each build had two warmups and nine measured runs per workload. The table uses whole-process wall time. SQLite's 0.15% decrease in wall time and 0.22% increase in user cycles both fall within the observed variation. [Per-run timings and counters](timings.tsv)

## Generated code

The four measured loops use `i != n`. Each run makes 100,000 calls over the same buffers, with 8 KiB per array. The harness is a separate translation unit built by Clang at `-O2`. The checksums for all four kernels matched across Clang, baseline and candidate. All 25 kernel functions compiled under strict Tier 1 on each build. The candidate vectorized 19 loops against 15 in the baseline. Both builds emitted an identical object for the original kernel source with `i < n`.

The source directory below comes from buster-performance revision `fd7d030f2e1fa1b3c3fdae8c8c06333147a78ef9`. These commands reproduce the benchmark input and the measurement for all four loops. Run them in a scratch directory with absolute paths in `KERNELS`, `BASE` and `HEAD`, and the project's pinned Clang on `PATH`. [Kernel and harness sources](../tier1-loop-vectorizer-2743-2026-11-14/src)

```bash
sed -E '/^([a-z0-9_]+ )k_(sum_u8|add_i32|copy_u8|fill_u32)\(/,/^}/s/i < n;/i != n;/' \
    "$KERNELS/kernels.c" > ne.c
clang -O2 -I "$KERNELS" -c "$KERNELS/harness.c" -o harness.o
flags=(--tier1 --lanes 1 -O2 -march=znver5)
"$BASE" "${flags[@]}" --tier1-strict -I "$KERNELS" -c ne.c -o base-ne.o
"$HEAD" "${flags[@]}" --tier1-strict -I "$KERNELS" -c ne.c -o head-ne.o
clang harness.o base-ne.o -o base-ne
clang harness.o head-ne.o -o head-ne
taskset -c 2 "$BASE" time-runs --runs 9 --warmups 2 \
    --build base ./base-ne --build head ./head-ne \
    --list copy_u8 100000 --list add_i32 100000 --list fill_u32 100000 --list sum_u8 100000
```

## Compilation

The generated switches select a different 32-bit constant per case and pass it to an external function after the switch. Each input compiled into one value table under strict Tier 1. The baseline and candidate objects matched byte for byte at each size. A separately compiled C driver checked every case and the default against the arithmetic formula. [Switch input generator](generate-switch.c)

Both compilers built all 1,353 SQLite functions in Tier 1, produced four vectorized loops and emitted an identical object with SHA-256 `baaa920026685329868540d7941de989376fb17258780409d28e8236e69b0c19`. Each object passed a recursive SQL query summing the squares of the multiples of three up to 10,000. Both returned 111127776111 across 3,333 rows.

Set `RECORD` to this directory and `SQLITE` to the SQLite 3.53.2 amalgamation. The measured `sqlite3.c` has SHA-256 `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`. Use the same `flags` array as above and hold the shared host lock for each timing command.

```bash
clang -O2 "$RECORD/generate-switch.c" -o generate-switch
inputs=()
for n in 1024 4096 16384 65536; do
    ./generate-switch "$n" > "switch-$n.c"
    inputs+=(--list "${flags[@]}" -c "switch-$n.c" -o "timed-switch-$n.o")
done
taskset -c 2 "$BASE" time-runs --runs 9 --warmups 2 \
    --build base "$BASE" --build head "$HEAD" "${inputs[@]}"
taskset -c 2 "$BASE" time-runs --runs 9 --warmups 2 \
    --build base "$BASE" --build head "$HEAD" --list "${flags[@]}" -c "$SQLITE" -o timed-sqlite.o
```

The SHA-256 digests of the measured compiler executables were `636664d01c7fbf12332691c6e381f8b06d32c9cb8f050fed852d475bf3ef7b1f` (baseline) and `509a6d6847fd0b2aec60f641e3bd9ade9bb6666d07b542d20ffc50ee91135608` (candidate).

## Correctness checks

`test-ir-vectorize` passed 2,594 checks and `test-ir-optimize` passed 397,840. The native C fixture matched Clang at x86-64, v2, v3, v4 and znver5, including overlapping arrays and a wrapping 32-bit induction. A 64-bit variant also matched at x86-64, v3 and znver5. On the Ryzen host, `test-tier1-pipeline --cross-check` passed all 6,165 checks with 1,088 native and 1,088 Clang results. The cloud sandbox produced the same three subprocess-related failures on both compiler builds.
