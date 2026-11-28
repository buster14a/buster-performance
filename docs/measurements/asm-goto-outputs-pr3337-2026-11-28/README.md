# Direct Tier 0 asm goto with outputs on the Ryzen 7 9700X

The compiler before PR #3337 at `4704727a179ef530eb9a7b61a4276c8b06508166` and the PR head at `fd52794905ed9c0124805b9d71aa9310e32e4d3a` compiled the same mixed `sign` and `hit` workload. The disassembly shows how `hit` sends its output to the appropriate C label. Each executable returned `1699999997` for 200 million iterations in every sample. The instruction count fell. Median cycles were effectively flat.

| Counter | Parent median | Head median | Change |
| --- | ---: | ---: | ---: |
| cycles:u | 2,402,536,431.00 | 2,400,405,493.00 | -0.089% |
| instructions:u | 18,010,824,272.00 | 16,635,824,270.00 | -7.634% |
| branch-misses:u | 3,658.00 | 3,525.00 | -3.636% |
| task-clock | 435.95 | 434.85 | -0.252% |

Seven pairs alternated order, starting with the head. Each native build and run used the project's exclusive lock. The samples used CPU 2, pinned Clang 23.1.4 for linking, and Linux perf user-space instruction and cycle counters. Task clock is in milliseconds. The timed region includes the entire executable, including `sign`, remainder calculations and output handling. [Fixture](../asm-goto-direct-2351-2026-11-12/goto.c) · [Issue 2351](https://github.com/buster14a/buster/issues/2351) · [PR 3337](https://github.com/buster14a/buster/pull/3337).

For each revision, run `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release`. Compile the fixture using `build/compiler -c goto.c -o subject.o`, link with `clang -no-pie subject.o -o subject` and run `taskset -c 2 perf stat -x, -e cycles:u,instructions:u,branch-misses:u,task-clock ./subject 200000000` under the host lock. The fixture SHA-256 is `495bf4d1b14079ad8010d027074a0e532dc26b9f70220e1432b4c7c713232b65`. [Samples and disassembly](receipts/) · [Binary digests and host](environment.txt).
