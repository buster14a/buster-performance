# Integer selection of floating literal bits on the Ryzen 7 9700X

Buster main at `a65eb9019` and PR #3624 at `381eb5e184bf1bf03021f1e3fb39e2731e20c8ff` compiled the same scalar conditional sum. The earlier PR head increased cycles by 13.18% for Zen 5 and 21.30% for baseline x86-64. The revised loop selects the integer bit pattern with a conditional move and transfers the result to the floating register once per iteration. [Earlier measurement](../floating-conditionals-pr3624-2026-11-26/) · [PR 3624](https://github.com/buster14a/buster/pull/3624).

| Target | Counter | Main median | Revised median | Median paired change |
| --- | --- | ---: | ---: | ---: |
| znver5 | cycles:u | 231,222,977 | 222,471,924 | -3.86% |
| znver5 | instructions:u | 916,494,028 | 834,574,016 | -8.94% |
| x86-64 | cycles:u | 231,383,124 | 227,526,998 | -1.69% |
| x86-64 | instructions:u | 916,494,030 | 834,574,049 | -8.94% |

The five pairs per target alternated order on CPU 2 under the exclusive project lock. Every executable printed `check 163838738`. The fixed-seed driver calls `k_dboth` 20,000 times over windows of 4,096 integers. Each binary used one code placement. The counters include initialization and the driver. [Samples](samples/) · [Measured kernel](kernels.c) · [Driver](driver.c) · [Code section digests](text.sha256).

Compile the kernel at each revision with `build/compiler --tier1 --tier1-strict -O2 --tier1-passes=-vectorize -march=TARGET -c kernels.c -o kernel.o`. Link with pinned Clang 23.1.4 using `clang -O2 -no-pie driver.c kernel.o -o bench`. For each run use `taskset -c 2 perf stat -x, -e cycles:u,instructions:u ./bench dboth` under the shared lock. The four disassembly files show the whole measured function. The candidate Release build reproduced both timed objects byte for byte.
