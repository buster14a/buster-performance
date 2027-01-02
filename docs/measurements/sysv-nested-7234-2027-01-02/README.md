# SysV wide unions with nested aggregates

[Diagnosis PR #7242](https://github.com/buster14a/buster/pull/7242) provides the test cases for [#7234](https://github.com/buster14a/buster/issues/7234), #7235, #7236, #7237, #7240 and #7241.
The baseline is its merge commit `aaa67368e87d18788a44061aef8bbfd421d63b2f`.
The correctness tests ran on Linux x86-64 with AVX2 and AVX-512, using Clang 23.1.4 (LLVM `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`) and GCC 14.2.0.

## Baseline

The two original v3 replays each have eight wrong Buster-to-reference or reference-to-Buster pairings.
Replay A loses the upper half of the 32-byte value with either optimizing reference caller.
Replay B puts the 18th argument in the wrong location and shifts the 19th.
Its optimized callee also reports the separate #6352 fallback. The active-member tests compile under `--opt-strict` at `-O2`.

| Observations | v3 | v4 | Combined |
| --- | ---: | ---: | ---: |
| Affected defined-C cases passing | 0/768 | 0/896 | 0/1,664 |
| Register, padding and spill controls passing | 448/448 | 576/576 | 1,024/1,024 |
| GNU unnamed-only diagnostic passing | 0/64 | 0/64 | 0/128 |

Of the 1,664 affected observations, 1,480 reported a mismatch and 184 a SIGSEGV. Each line in `base/matrix.tsv` names both translation units and the actual caller and callee. The programs read only the active member. The unnamed-only GNU extension runs separately.
In the unchanged gate, PASS in `base/focused.log` means that the failures matched the diagnosis. Inspect `base/locations.txt` for the register and memory observations.
Indices 0, 1, 2 and 3 in `assembly.txt` are Clang, GCC, Buster at `-O0` and Buster at `-O2`. Set 0 is v3 and set 1 is v4.
The Clang and GCC assembly shown there comes from the gate's `-O0` builds.

## How to reproduce

Use the repository's `docs/commands/wavefront.md` build commands for `buster-opt`, once with the flags from `BUSTER_HOST_ARCH=v3 ./build.sh print-host-flags` and once with `BUSTER_HOST_ARCH=vector`. Put the drivers at `build/v3/buster-opt` and `build/vector/buster-opt`. Use Clang 23 on PATH and its resource headers at `/usr/lib/clang/23/include`.
Run the following from the buster root with `E` set to the absolute path of this directory and `D` set to a new absolute scratch directory.

```sh
mkdir -p "$D/matrix" "$D/focused"
clang -std=c17 -O2 -Wall -Wextra -Werror "$E/run-matrix.c" -o "$D/run-matrix"
"$D/run-matrix" "$D/matrix" --baseline > "$D/matrix.tsv" 2> "$D/matrix.log"
clang -O2 -Wall -Wextra -Werror -I. "$E/wide_gate.c" -o "$D/wide_gate"
"$D/wide_gate" "$PWD/build/v3/buster-opt" "$D/focused"
clang -O2 -Wall -Wextra -Werror src/tests/compiler/calls.c -o build/wf_calls
build/wf_calls replay v3:01001531b0001000b10001 --modes src/samples/compiler/search/modes.tsv --profile v3/v3/plain --dir "$D/01"
build/wf_calls replay v3:05247010015500470111561b01176047b1025137b231211061107b7g5O3012 --modes src/samples/compiler/search/modes.tsv --profile v3/v3/plain --dir "$D/05"
```

Omit `--baseline` on a fixed compiler. Both Buster host versions target both v3 and v4. For each host and target, cross Buster `-O0` and `-O2` with Clang and GCC at both `-O0` and `-O2`, swap the sides, and run both caller directions. Each target has 32 executable pairings for the main regression, then 32 more for the GNU test. Each observation must occur exactly once for each expected case and direction. An unexpected child launch failure, truncated output, failure to compile or link, or missing case stops the harness.

The additional `exact-links.tsv` recompiles each original v3 replay's generated `caller.0.c` and `callee.0.c` with either target ISA. This keeps the original signature fixed. Redrawing the same token digits with a v4 prefix changes the vector widths. The vector host's Buster driver uses `--host-tier=zen5` and `--opt-report --opt-verify` at `-O2`. Reference compilers use `-std=gnu17 -fno-strict-aliasing -fno-pie -w`. Link each pair with its replay's `around.o` using `clang -no-pie -fuse-ld=lld` and require row 0 to report `ok` followed by `end`. The two identifiers 01 and 05 denote the first and second token above. Of the 64 baseline links, four with a GCC `-O0` caller for 01 happen to pass, which is why the active-member matrix and the independent location probes matter.

The `seed-1424587-*.tsv` tables preserve the first four fields of `wf_calls run --config TARGET --cases 1..80 --seed 1424587 --modes src/samples/compiler/search/modes.tsv --profile PROFILE --no-shrink --events FILE`. Use `v3/v3/plain` for v3 and `vector/v4/plain` for v4. Separate the raw `wrong` events from `split` (the reference compilers disagree) and `fallback` (optimizer coverage). The search exits nonzero for any of these.

The separate `stress.c` checks the same ABI across member orders, two array layers, nested unions, and shared types behind 48 wrappers. Build once as a caller and once with `-DCALLEE` at `-march=x86-64-v3 -DWIDTH=32` or `-march=x86-64-v4 -DWIDTH=64`. Link with `clang -no-pie -fuse-ld=lld`. Each line in `stress-output.log` under a binary name is output from that binary. Reference-to-reference links passed at both levels and widths. The affected cases on the baseline can also fault before printing, so use the forked matrix for precise mismatch and signal counts.
