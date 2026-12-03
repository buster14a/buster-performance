# Compile time for deferred header macros on tape

Ryzen 7 9700X, December 3, 2026. Each change was built against Buster `0401fd140defac07ef3c268379786491e0c313d8`. A third build used their clean merge on the same baseline. All were Clang 23.1.4 Release builds with `BUSTER_HOST_ARCH=znver5` and `BUSTER_DEBUG_INFO=0`.

| Build | Source set | Baseline | Candidate | Wall time change | User cycles change |
|---|---|---:|---:|---:|---:|
| Project-header macros | [Lua](project-all-lua.log.gz) | 42.653 ms | 41.714 ms | −2.20% | −3.17% |
| Project-header macros | [musl string](project-all-string.log.gz) | 27.071 ms | 26.851 ms | −0.81% | −1.86% |
| Quoted macro bodies | [Lua](strings-all-lua.log.gz) | 42.943 ms | 42.685 ms | −0.60% | −0.32% |
| Quoted macro bodies | [musl string](strings-all-string.log.gz) | 27.206 ms | 26.888 ms | −1.17% | −5.28% |
| Both changes | [Lua](combined-all-lua.log.gz) | 42.468 ms | 41.139 ms | −3.13% | −4.13% |
| Both changes | [musl string](combined-all-string.log.gz) | 26.996 ms | 26.498 ms | −1.84% | −7.70% |

The project-header change was `4cb5edcb6786c5e1fe9b1f4abf72a97bb1a4a017`. The quoted-body change was `0bba3d4f4f856cd9f3e79e72d36310158791a49e`. [PR #4037](https://github.com/buster14a/buster/pull/4037) · [PR #4038](https://github.com/buster14a/buster/pull/4038)

## Workloads and aggregation

The Lua set contains all 34 `src/*.c` files in Lua 5.4.8, including both command-line programs. Each source used `-DLUA_USE_JUMPTABLE=1`. The musl set contains all 72 `libc/musl/src/string/*.c` files from the frozen `preprocessor-391e729af658` corpus. It uses the project’s musl include paths, `-w -std=c99 -ffreestanding -D_XOPEN_SOURCE=700`. Both sets used the frozen target predefines. Each log includes the exact compiler arguments and source paths.

We ran Buster’s `time-runs` on CPU 2 under the exclusive host lock. It started a separate compiler process for each source and interleaved three executable copies per build, with two warm-up rounds and nine measured rounds. For each round and copy, we summed the elapsed times of all translation units. Each table entry is the median of those 27 totals. The measurements exclude linking. In a separate check, all 106 files compiled through tape, and each normal and debug object was byte-identical to its baseline. [Project-header checks](project-objects.log) · [Quoted-body checks](strings-objects.log) · [Combined checks](combined-objects.log)

To reproduce the totals from the raw logs, run the following command in this directory.

```sh
python3 totals.py *-all-*.log.gz
```

## Individual compilations

A separate run used 18 measured rounds and three copies, giving 54 invocations per build and input. The SQLite amalgamation took 0.22% less wall time with project-header macros, 0.29% more with quoted macro bodies, and 0.01% more with both changes together. [Project-header SQLite](project-sqlite.log) · [Quoted-body SQLite](strings-sqlite.log) · [Combined SQLite](combined-sqlite.log)

The Lua files `lfunc.c` and `llex.c` took 4.04% and 3.93% less time with project-header macros. The quoted-body change reduced a default-flags compilation of `int sum(int a,int b){return a+b;}` by 2.56%. [Lua lfunc](project-lua-lfunc.log) · [Lua llex](project-lua-llex.log) · [Default-flags compilation](strings-plain.log)
