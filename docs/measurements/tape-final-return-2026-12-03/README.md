# Shared epilogues for final returns in tape-generated functions

On the frozen SQLite amalgamation the candidate removed a second `leave; ret` in 1,621 of the 2,674 defined functions. Their symbol sizes totaled 939,986 bytes on the base and 936,744 bytes on the head. Function alignment reduced the net `.text` saving to 2,850 bytes, from 959,654 to 956,804. [Compiler PR](https://github.com/buster14a/buster/pull/4034)

For the native comparison, Buster compiled the frozen SQLite amalgamation with its standard `--tape -c` compile-count flags. Clang 23.1.4 compiled the SQLite speedtest1 driver once with `-O2`. Both executions linked that same driver using `-no-pie -lm -ldl -lpthread`. The compiler invocations used the macro set `SQLITE_OMIT_LOAD_EXTENSION`, `SQLITE_THREADSAFE=0`, `SQLITE_ENABLE_MEMSYS5`, `SQLITE_ENABLE_RTREE`, the pinned GNU17 predefines, frozen system include directories, `--target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc`, and the frozen amalgamation include directory. The native receipt records both source digests, the common driver object, and both SQLite libraries and executables.

## Locked Ryzen 7 9700X

The frozen SQLite library was compiled using Buster and linked with a common Clang-built speedtest1 driver. All 21 executions of `--memdb --size 8 --testset main --verify` produced the same verification hash. Elapsed-time ranges for the three binaries overlapped. This workload establishes a code-size improvement and gives no clear runtime change.

| Workload | Base median (ms) | Candidate median (ms) | Identical base copy (ms) | All samples |
| --- | ---: | ---: | ---: | --- |
| Run the generated SQLite speedtest1 executable | 121.132 | 121.511 | 121.337 | [Receipt](benchpress/speedtest-main/README.md) |

The base and candidate took medians of 121.277 and 121.388 ms of CPU time, respectively. Median retired user instructions differed by fewer than eight. The verified result was `1473994 1817f6a4d60b352d56d67c322d0a479e4e14eecc3ce68b3a`. The raw perf commands show the actual program arguments.

Each row includes one warmup per binary and six measured runs per binary in balanced order. Each invocation separately acquired the host lock. Each receipt links the result to exact input and build hashes, raw hardware counters, output checks and host load.

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
