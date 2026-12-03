# Reuse repeated narrow string literals in tape objects

Lua 5.4.8 with its public API checks enabled uses the same diagnostic text at many call sites. Tape emitted a separate copy for each occurrence. Across all 33 translation units in the Lua interpreter build, pooling reduced the string sections from 23,932 to 15,154 bytes (36.7%) and total object size from 585,584 to 576,768 bytes. Lua’s API implementation alone went from 10,318 to 4,037 string bytes. SQLite’s release amalgamation went from 32,532 to 29,307. [Compiler change](https://github.com/buster14a/buster/compare/a86d7d8aaef9a7c14763f084865cd48491c21cd7...01404638e3dd9ab9f06a943c1d992c3e462f738b)

A translation-unit-local cache retains two literal offsets per set in 512 sets. It adds 8 KiB to the zero-initialized compiler state. The stored size includes the implicit terminator and a three-bit tag filters equal-length misses. Every hit verifies all decoded bytes, including interior NULs. Adjacent tokens are joined before lookup. Eviction leaves existing ELF references valid. Writable character arrays receive their own initializer storage. The cache is bounded for unique or colliding inputs.

## Object and program checks

| Workload | Base string bytes | Candidate string bytes | Base object bytes | Candidate object bytes |
| --- | ---: | ---: | ---: | ---: |
| Lua 5.4.8 API checks, all 33 units | 23,932 | 15,154 | 585,584 | 576,768 |
| Lua lapi.c | 10,318 | 4,037 | 53,656 | 47,368 |
| SQLite release | 32,532 | 29,307 | 1,449,024 | 1,445,792 |
| SQLite MEMDEBUG | 32,606 | 29,355 | 1,455,152 | 1,451,904 |
| SQLite DEBUG | 162,969 | 162,969 | 4,076,424 | 4,076,424 |
| 16,384 occurrences of 64 distinct literals | 1,589,248 | 6,208 | 2,115,160 | 532,120 |
| 16,384 unique or intentionally colliding literals, each | 1,589,248 | 1,589,248 | 2,115,160 | 2,115,160 |

All 33 Lua objects identify tape as their producer. Nine were byte-identical. The SQLite DEBUG control and both all-unique data sets were also byte-identical. SQLite release and MEMDEBUG used tape. The structural checker compared 39 pairs of unstripped ELF objects. It verified the same section names, flags, alignments, machine code, symbols, relocation offsets and symbol identities. Every changed relocation addend targeted the literal section. The TSV columns give the workload, base and candidate complete bytes, base and candidate string bytes, text bytes, literal relocation count, changed addend count and complete-file identity. [Object results](objects.tsv) · [Independent ELF checker](compare-elf.c)

The complete baseline and candidate Lua builds each passed the upstream 5.4.8 portable test suite and 131,072 API round trips. An independent driver checked all 1,589,248 bytes of each generated data set for both compilers. The data exercise embedded NULs, escapes, adjacent tokens, equal-length strings, hash collisions and revisits after eviction. The ordinary and sanitizer candidate compilers each passed 116 tape fixtures at four windows, 208 refusal cases, 122 debug objects, six GDB checks, nine upstream SQLite CLI tests and four repository scripts. [Data generator](generate.c) · [Byte oracle](data-driver.c) · [Lua API oracle](lua-api.c)

## Locked Ryzen 7 9700X

Both compilers were Release builds for znver5 on the approved benchpress host. Every build and measurement acquired its exclusive lock. The timed child used CPU 2, the performance governor and CLOCK_MONOTONIC_RAW, from fork through wait4. Each row used a warmup and 12 observations per side in six counterbalanced orders repeated twice. The third executable was a byte-identical copy of the base. Every compilation wrote a fresh tmpfs object and verified its SHA-256. All ten measured reference objects matched the independent replay byte for byte. Every program run checked its output. The two program rows used Lua lapi.c with common helper objects and SQLite speedtest1 main, size 8, in memory.

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua-lapi | 1.891 | 1.905 | 1.912 | 16,376,239 | 16,389,201 |
| repeated | 3.138 | 2.718 | 3.162 | 47,046,822 | 48,071,876 |
| sqlite | 13.719 | 13.810 | 13.773 | 155,868,144 | 155,976,126 |
| unique | 3.120 | 3.290 | 3.136 | 47,046,781 | 48,270,202 |
| colliding | 3.158 | 3.250 | 3.143 | 47,046,823 | 49,221,824 |
| api | 3.820 | 3.797 | 3.814 | 84,083,898 | 84,083,898 |
| speedtest | 121.395 | 121.514 | 121.301 | 1,672,909,121 | 1,672,908,598 |

Repeated-literal compilation improved by 13.4%. All-unique and collision-heavy compilations took 5.4% and 2.9% longer, respectively. SQLite compilation moved from 13.719 to 13.810 ms and its verified speedtest from 121.395 to 121.514 ms. The first revision took 3.349 ms on the all-unique input against a 3.112 ms base. Filtering equal-length misses reduced candidate instructions on that input from 48.94 to 48.27 million. The receipts retain both 273-sample series. [Final samples](benchpress/samples.tsv) · [Counters and outputs](benchpress/perf.txt.gz) · [Artifact hashes](benchpress/artifacts.tsv) · [Host load](benchpress/host-load.txt.gz) · [Timer](benchpress/timed-child.c) · [First revision](benchpress/first-revision/samples.tsv)

## Replay

Build Buster at base `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and candidate `01404638e3dd9ab9f06a943c1d992c3e462f738b`. Download Lua 5.4.8 and its matching test suite. Their archive SHA-256 values are `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae` and `9581d5a7c39ffbf29b8ccde2709083c380f7bbddbd968dcb15712d2f2e33f4e5`. Use the project's frozen preprocessor-391e729af658 compiler inputs and pinned Clang 23.1.4. [Lua release](https://www.lua.org/ftp/lua-5.4.8.tar.gz) · [Portable tests](https://www.lua.org/tests/lua-5.4.8-tests.tar.gz) · [Input hashes](inputs.sha256)

```sh
BASE=/absolute/base/build/compiler HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/toolchain/bin/clang BUSTER_FROZEN_CORPUS=/absolute/corpus \
LUA_SRC=/absolute/lua-5.4.8/src LUA_TEST_ARCHIVE=/absolute/lua-5.4.8-tests.tar.gz \
OUTPUT_DIR=/tmp/buster-literal-replay bash replay.sh
```

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
