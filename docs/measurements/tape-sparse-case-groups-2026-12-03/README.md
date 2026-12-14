# Sparse switches with shared destinations on tape

SQLite 3.53.2 ran a verified JSON query workload 1.09× as fast (4.884 to 4.486 ms) on the locked Ryzen 7 9700X. A mixed character classifier ran 2.02× as fast. The Lua 5.4.8 lexer retired 2.46 million fewer user instructions on a parser workload, with similar elapsed time. The full SQLite speedtest1 main workload also showed similar elapsed time. [Compiler revision](https://github.com/buster14a/buster/commit/c913f81c85101cd917c16ddd258c4f6511cf629e)

## Workload and generated code

The tape compiler emits a jump table for dense switches and a sequence of comparisons for sparse ones. A source census over 59 SQLite, Lua and musl compilation inputs found 24 sparse switches with at least eight labels on the tape path. SQLite’s JSON parser had 37 labels spanning 0 through 239. Lua’s lexer had 28 spanning −1 through 126. Consecutive labels for digits, punctuation or enum members often jump to the same body. The original code compared each label separately. [Census rows](census.tsv) · [Instrumentation applied only to the base compiler](census.patch)

For a run of at least three distinct values that fills an interval of at most 64 values, the candidate tests the interval with one unsigned comparison. When the interval contains holes and at least six labels, a bounds check and a 64-bit bit test dispatch to the common destination. The bounds check excludes out-of-range values before the hardware can reduce the bit index modulo 64. Dense tables, singleton comparisons, and switches with separate destinations use their existing strategy.

| Input | Base .text bytes | Candidate .text bytes | Detail |
| --- | ---: | ---: | --- |
| SQLite amalgamation | 959,654 | 959,302 | All eight functions whose symbol size changed shrank. The JSON text-to-blob parser went from 5,308 to 5,238 bytes. |
| Lua llex.c | 9,547 | 9,467 | The lexer went from 2,525 to 2,449 bytes and the token formatter from 136 to 117. |
| 192 generated functions and dispatcher | 96,648 | 22,776 | Generated masks vary label order, width, population, offset and signed/unsigned boundaries. |
| Mixed classifier, function only | 153 | 108 | The otherwise identical classifier that gives every label a separate result produced a byte-identical object. |

The section totals include alignment. The SQLite object has 2,674 text symbols and the Lua object has 24. [Individual symbol sizes](symbols.tsv) · [Object SHA-256](objects.sha256)

An independent driver checked 589,856 dispatches per compiler, including nested switches, fallthrough, negative values, signed boundaries, upper-half 64-bit constants and gaps separated by multiples of 64. Another driver checked 444,096 calls per compiler against the masks used to generate 192 switch functions. The SQLite CLI agreed across Clang, Tier 0, Tier 1 and tape on nine official scripts and four repository scripts. The upstream Lua 5.4.8 suite reached `final OK !!!` in portable user mode on both CLIs, each linked from the tape-produced lexer and identical Clang-built objects for the other Lua sources. The ordinary and sanitizer builds both passed the tape cross-check with 116 fixtures at four window sizes, 208 refusal cases, 122 debug objects and six GDB probes. [Oracle results](results.txt)

## Locked Ryzen 7 9700X

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 8.321 | 8.350 | 8.324 | 182,256,084 | 179,796,718 |
| sqlite | 4.884 | 4.486 | 4.884 | 100,115,705 | 94,466,159 |
| classify | 5.628 | 2.781 | 5.602 | 99,370,691 | 53,713,600 |
| early | 2.074 | 2.076 | 2.079 | 42,175,087 | 44,272,240 |
| control | 5.371 | 5.365 | 5.375 | 99,369,552 | 99,369,552 |
| speedtest | 121.100 | 121.231 | 121.749 | 1,672,909,109 | 1,672,904,102 |

The Lua client compiled and executed a checked 768-statement numeric/comment-heavy program 32 times. The SQLite JSON client verified four SQL results per query across 512 parses of 48-record documents. The mixed classifier contained digits, vowels and misses. Its early-hit control always took the first original label and retired one extra instruction per call. The separate-destination control used byte-identical Buster-generated objects. The speedtest1 control ran SQLite’s upstream main test set with `--memdb --size 8 --testset main --verify`.

Both compiler executables were built with `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8`. Pinned Clang 23.1.4 built the common drivers and support code and linked the executables with `-no-pie`. All 12 native kernel objects matched the corresponding Debug compiler output SHA-256 and all 234 executions passed their digest checks. Host benchpress used Linux 6.18.50-2-lts, CPU 2, the performance governor and perf 7.2.9-1. The project lock covered each build or invocation. After one warmup per executable, each workload used 12 measured samples per executable. BHC, HCB, CBH, BCH, HBC and CHB were repeated twice, with C a byte-identical copy of the base program. The timer covered fork through wait4 with CLOCK_MONOTONIC_RAW. The user-mode perf counters include the common timer and child. The sample files retain the observations for all controls. [Samples](benchpress/samples.tsv) · [Artifact hashes](benchpress/artifacts.tsv) · [Raw counters, timers and results](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Timer](benchpress/timed-child.c)

## Correctness replay

Build base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `c913f81c85101cd917c16ddd258c4f6511cf629e` with `BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3`. Use Clang 23.1.4 and the repository’s frozen `preprocessor-391e729af658` corpus. The released Lua archive SHA-256 is `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae` and its test archive SHA-256 is `9581d5a7c39ffbf29b8ccde2709083c380f7bbddbd968dcb15712d2f2e33f4e5`. [Lua 5.4.8](https://www.lua.org/ftp/lua-5.4.8.tar.gz) · [Official Lua test suite](https://www.lua.org/tests/lua-5.4.8-tests.tar.gz)

```sh
BASE=/absolute/base/build/compiler \
HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/llvm-23.1.4/bin/clang \
BUSTER_FROZEN_CORPUS=/absolute/preprocessor-391e729af658 \
BUSTER_LUA_SOURCE=/absolute/lua-5.4.8/src \
LUA_TEST_ARCHIVE=/absolute/lua-5.4.8-tests.tar.gz \
OUTPUT_DIR=/tmp/buster-switch-replay bash replay.sh
```

The implementation, fixtures and drivers are original. SQLite, musl and Lua are unmodified external inputs with their upstream terms. [Compiler command lines](compile-real.sh) · [Replay](replay.sh)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
