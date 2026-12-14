# Compact enum switches on tape

Ryzen 7 9700X on December 2, 2026. Both builds used Clang 23.1.4 Release, `BUSTER_HOST_ARCH=znver5` and `BUSTER_DEBUG_INFO=0`. The baseline was `5b29d9efe983af16dbaa6730c874aca13ba6e434`. The candidate was `85e70e035bea30e55b3efc9cbffdc8f4d51e0792`. [Compiler PR #4026](https://github.com/buster14a/buster/pull/4026)

| Input | Baseline median | Candidate median | Wall time change | User cycles change |
|---|---:|---:|---:|---:|
| [SPIR-V C utilities](spirv.log) | 1.051 ms | 0.770 ms | -26.78% | -37.09% |
| [4,096 shuffled cases](switch4096.log) | 5.369 ms | 0.527 ms | -90.18% | -94.12% |
| [llhttp 9.3.0](llhttp.log) | 1.398 ms | 1.386 ms | -0.87% | -1.40% |
| [Lua 5.4.8 VM](lua.log) | 2.259 ms | 2.252 ms | -0.31% | -0.14% |

Each workload ran under the exclusive host lock on CPU 2. Buster’s `time-runs` interleaved three executable copies per build, with two warm-up rounds and eighteen measured rounds. Each median covers 54 complete compiler invocations per build. Every input produced a tape object that matched the baseline byte-for-byte. The logs include complete commands, individual timings and hardware counters. The frozen corpus was `preprocessor-391e729af658`.

The SPIR-V translation unit compiles the upstream generated C utilities, including opcode names and result types. Place the following wrapper beside the pinned header. [SPIR-V header](https://github.com/KhronosGroup/SPIRV-Headers/blob/127dc5fe0939f6669466a0ccef816f8b1f6c70fd/include/spirv/unified1/spirv.h)

```c
#define SPV_ENABLE_UTILITY_CODE
#include "spirv.h"
const char *name(SpvOp op) { return SpvOpToString(op); }
```

The stress input uses one enumerator per case. The generator writes 4,096 cases in a shuffled order and reproduces the timed input. [Generator](generate.py)

The controls were llhttp’s generated parser with generic x86-64 Clang 23.1.4 predefines and Lua’s VM with `-DLUA_USE_JUMPTABLE=0`. The per-copy wall time differences on both include zero. [llhttp source](https://github.com/nodejs/llhttp/blob/86b83a59786caebd581f38d613c64c9e8c52c79e/src/llhttp.c) · [Lua source](https://www.lua.org/source/5.4/lvm.c.html)
