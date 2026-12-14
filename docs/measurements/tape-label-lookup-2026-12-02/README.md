# Label lookup in Buster's tape compiler

The generated llhttp 9.3.0 parser compiled in 1.292 ms with labels indexed by identifier, down from 1.406 ms with a linear scan. SQLite and the Lua VM changed by less than 0.4% in wall time.

| Translation unit | Baseline wall (ms) | Indexed wall (ms) | Wall change | User cycles change | Identifier comparisons, baseline → indexed |
| --- | ---: | ---: | ---: | ---: | ---: |
| llhttp generated parser | 1.406 | 1.292 | −8.11% | −10.98% | 443,487 → 1,642 |
| Generated function with 4,096 labels | 3.679 | 0.401 | −89.09% | −94.45% | 16,777,216 → 8,191 |
| Lua 5.4.8 VM | 2.323 | 2.316 | −0.31% | −0.03% | 8,000 → 178 |
| SQLite amalgamation | 12.779 | 12.790 | +0.08% | +0.12% | 2,262 → 840 |

Both compilers were built from Buster `8a4e608b67542a2002d4af9ec4dec5025459d91a` with Clang 23.1.4, `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release`. The indexed build applied the patch later committed as `ab183b4ca`. Its diff has SHA-256 `cf9dbeae7789db837f30b19591b707731e412eecf0e91a247366df0227817b92` on both revisions. Both builds wrote byte-identical objects bearing the `buster tape` producer for every input in the table. [Compiler change](https://github.com/buster14a/buster/commit/ab183b4ca6d1dc831c61ec6c8a044a16bc2021a1)

Each timing used the project's exclusive lock on the Ryzen 7 9700X, pinned to CPU 2. Buster's `time-runs` interleaved two builds with three executable copies per build, two warmup rounds and 18 measured rounds. Wall times are medians over 54 complete compiler processes per build and input. The identifier comparisons came from separate instrumented builds on the same inputs.

The llhttp input was the release's unmodified `src/llhttp.c` with its public include directory and the baseline x86-64 output target. Its predefines came from Clang 23.1.4 with `-dM -E -std=gnu17 --target=x86_64-linux-gnu -march=x86-64 -x c /dev/null`. The generated parser compiled via the tape path with those options. [llhttp source](https://github.com/nodejs/llhttp/blob/86b83a59786caebd581f38d613c64c9e8c52c79e/src/llhttp.c)

The other units used the predefines and headers in Buster's frozen corpus `preprocessor-391e729af658`. The Lua input was `src/lvm.c` with `-DLUA_USE_JUMPTABLE=1`. SQLite used the corpus amalgamation and the compile-count job's feature flags. Each log includes the compiler arguments, per-run counters and per-copy medians. [llhttp](llhttp.log) · [4,096 labels](labels-4096.log) · [Lua](lua.log) · [SQLite](sqlite.log)

The stress input is one function with a forward jump to each successive label. This command reproduces it byte for byte.

```sh
awk 'BEGIN {
    print "int main(void) { goto label0;"
    for (i = 0; i < 4095; i++) printf "label%d: goto label%d;\n", i, i + 1
    print "label4095: return 0;\n}"
}' > labels-4096.c
```
