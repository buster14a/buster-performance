# Atomics, bit scans and SSE instructions by inline assembly in buster-wf-opt (buster#6094), 2026-12-25

[#6420](https://github.com/buster14a/buster/pull/6420), after [#6400](https://github.com/buster14a/buster/pull/6400)
([its record](../wavefront-inline-asm-6094-2026-12-24/README.md)): the optimizer compiles musl's `lock` templates, `pause`, `hlt`, `bsf`, `bsr` and
its SSE templates itself. It also makes an `asm` statement without its `;` an error in both compilers.

## Compile time

`buster-wf-opt -O2`, head `ad77925d7` over its base `8860868f1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `070465a0f2d93dbe`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0061 | 0.9975 | 1.0040 | 1.0007 | 1.0019 | 1.0005 | 1.0039 | 0.9998 | **1.0018** | 1.0061 | 0.9999 | 0.75% |
| shell | 1.0025 | 1.0018 | 1.0028 | 1.0018 | 1.0006 | 1.0005 | 1.0025 | 1.0017 | **1.0018** | 1.0028 | 1.0006 | 0.50% |
| lua33 | 1.0017 | 0.9975 | 0.9992 | 0.9964 | 1.0019 | 0.9941 | 0.9953 | 0.9985 | **0.9981** | 1.0019 | 0.9999 | 1.59% |
| musl1336 | 0.9917 | 0.9933 | 0.9988 | 0.9996 | 1.0011 | 0.9794 | 0.9963 | 0.9855 | **0.9932** | 1.0011 | 1.0010 | 1.22% |

Within the 1% gate: the slowest placement reads 1.0061.

`buster-wf-cc`, head `ad77925d7` over its base `8860868f1` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `f7c9c88f3deee0f3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0001 | 1.0016 | 1.0061 | 1.0002 | 1.0099 | 0.9999 | 0.9980 | 1.0053 | **1.0026** | 1.0099 | 1.0000 | 0.51% |
| shell | 1.0005 | 0.9978 | 1.0024 | 1.0001 | 1.0001 | 1.0004 | 1.0019 | 1.0001 | **1.0004** | 1.0024 | 1.0012 | 0.50% |

Within the 1% gate: the slowest placement reads 1.0099.

The 1.0099 is one file: of the head's four copies at `p2112`, one reads 1.0415 of `main`'s mean and the others 0.9994, 0.9998 and 1.0005. In
`buster-wf-cc` only the function that lowers `asm` statements changed, by 14 bytes, and it moved two hot functions by 16.

The commits after the timed head, `ad77925d7`, change tests, the checker `wf_equiv` and the guide, and merge `main`. The compiler's change is the
same, line for line. `optimizer/` and `default/` have the manifests and the samples.

## musl's functions

musl's 1,336 units at `-O2`:

| | before #6400 | after it | #6420 |
| --- | ---: | ---: | ---: |
| functions that take `-O0`'s code | 601 | 213 | 95 |
| of these for inline assembly | 515 | 127 | 9 |
| calls of the 515 that are left | 833 | 263 | 99 |
| `.text` | 784,270 bytes | 730,531 bytes | 720,573 bytes |

`fallbacks.txt` has the reasons for the 95. Of the 99 calls, 90 go to `fabs`, `sqrt`, `fabsl` and four more that are in units of their own. These
counts are about coverage and code size. No run time was measured.
