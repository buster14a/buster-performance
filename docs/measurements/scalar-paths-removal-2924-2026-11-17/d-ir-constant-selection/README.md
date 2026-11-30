# Packed constant selection on Zen 5

This comparison uses Buster’s per-lane IR constant select at `0d70e015c4e499a88c942d8fc73cbc2ebf795706` and its replacement with AVX-512 masked moves. The replacement has one operation for each IR lane width. The result has zeroes beyond the vector’s logical width. [Issue #3445](https://github.com/buster14a/buster/issues/3445)

The harness reproduces the original and replacement statements in separate functions. Clang 23.1.4 built both at `-O3 -march=znver5`. The test ran on CPU 2 of the Ryzen 7 9700X under the benchpress lock. Each cell compares every byte of the result on 128 inputs, including filled words above the logical width. It records eleven pairs of 4,096 calls and reverses their order each round. Mask kinds 0–3 are all-off, all-on, alternating and pseudo-random. Offsets are byte offsets from a 64-byte-aligned base.

| Vector width | Lane widths | Masks | Placements | At or below baseline |
| ---: | --- | ---: | ---: | ---: |
| 128 bits | 8, 16, 32, 64 | 4 | 3 | 48/48 |
| 256 bits | 8, 16, 32, 64 | 4 | 3 | 48/48 |
| 512 bits | 8, 16, 32, 64 | 4 | 3 | 48/48 |

All 18,432 byte comparisons agreed. The highest median paired TSC ratio was 0.1402 at 128 bits with 64-bit lanes, an 8-byte offset, and a pseudo-random mask. The median across all cells was 0.0810. The CSV retains every individual measurement. The archive contains both disassemblies and the native output.
