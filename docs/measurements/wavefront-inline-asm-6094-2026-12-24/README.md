# Functions with inline assembly in buster-wf-opt (buster#6094), 2026-12-24

`buster-wf-opt` gave a function with inline assembly `-O0`'s code, and no caller could take its body. [#6400](https://github.com/buster14a/buster/pull/6400)
compiles system calls and the read of the thread pointer, `mov %%fs:0,%0`.

## Compile time

`buster-wf-opt -O2`, head `c5e005887` over its base `ee9bb872c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ca85db753a04681c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0011 | 0.9979 | 0.9979 | 1.0022 | 1.0026 | 1.0044 | 0.9960 | 1.0016 | **1.0005** | 1.0044 | 0.9999 | 0.33% |
| shell | 1.0005 | 0.9987 | 0.9990 | 1.0001 | 1.0012 | 0.9985 | 1.0013 | 0.9989 | **0.9998** | 1.0013 | 1.0004 | 0.78% |
| lua33 | 0.9997 | 1.0001 | 0.9980 | 1.0035 | 1.0020 | 1.0043 | 1.0004 | 1.0017 | **1.0012** | 1.0043 | 0.9994 | 1.01% |
| musl1336 | 0.9791 | 0.9971 | 0.9831 | 0.9916 | 0.9848 | 0.9902 | 0.9859 | 0.9931 | **0.9881** | 0.9971 | 0.9976 | 1.82% |

Within the 1% gate: the slowest placement reads 1.0044.

The pull request's last head, `8860868f1`, has `main` merged once more. Its change to the compiler is the timed one but for one operation's number.
`sweep/` has the manifest and the samples.

## musl's functions

musl's 1,336 units at `-O2`:

| | `main`, `ce8d26ea8` | #6400 |
| --- | ---: | ---: |
| functions that take `-O0`'s code | 601 | 213 |
| of these for inline assembly | 515 | 127 |
| calls of the 515 that are left | 833, in 461 functions | 263, in 134 |
| `.text` | 784,270 bytes | 730,531 bytes |

`fallbacks.txt` has the reasons, from `--opt-report`. The calls were counted in the objects with `llvm-objdump -dr`.

## What a caller lost

Loops over musl's own inline functions (`cost/`), in cycles a call on the 9700X, kernel included for the system calls: the median of three runs, each the
best of nine. System call 110 (`getppid`) does almost nothing. The lock's two operations still take `-O0`'s code here.

| cycles a call | `main` | #6400 | clang -O2 |
| --- | ---: | ---: | ---: |
| syscall0 | 176.7 | 175.1 | 175.1 |
| syscall3 | 182.0 | 176.0 | 175.4 |
| syscall6 | 181.9 | 175.8 | 176.1 |
| get_tp | 5.1 | 1.5 | 0.0 |
| lock+unlock | 50.0 | 50.0 | 40.0 |

So a system call costs the program almost what it did, and most of the gain is code size. clang moves the read of the thread pointer out of its loop,
`buster-wf-opt` makes it in each turn.

```sh
buster-wf-opt -O2 -c cost.c -o cost.o; clang -O2 main.c cost.o -o cost; taskset -c 4 ./cost
```
