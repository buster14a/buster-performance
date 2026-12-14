# ELF section-bound discovery on the Ryzen 7 9700X

This experiment measured a change to an older checkout of Buster. The
experimental writer filtered linker-defined symbols in groups of 64
and reused each atom's section group during layout. Both builds used Clang
23.1.4, `BUSTER_HOST_ARCH=znver5` and `./build.sh --config Release`.
The baseline was Buster commit `a847fd0e625358fe201e364f709a91a5545fdc18`.
The modified writer's `executable_impl.c` had SHA-256
`35ed34395efd8677bd314826db6060ac2322f1b3492ce94b641e3401d38f3e16`.
Each run took the host lock separately.

The production writer gained a hash index for named sections in PR #3665.
The measurements below apply to the historical patch supplied here.
[Measured source patch](writer.patch) · [Production change](https://github.com/buster14a/buster/pull/3665)

## Named sections

The C fixture defines 256 named sections. Every third section has one
integer and each other section has two. The program checks the span and sum
of each section using its `__start_` and `__stop_` symbols. Both executables
ran successfully. Every timed compilation produced the same ELF file, with
SHA-256 `1463ba2197b503f95fab7b4d83486c643625ff79281a868c7c56c9df53e1da18`.

Nine pairs ran `taskset -c 2 COMPILER --time-stages sections.c -o OUTPUT`,
alternating which build ran first. Times are medians in milliseconds.

| Writer measurement | Baseline | Modified |
| --- | ---: | ---: |
| Count phase | 0.656 | 0.391 |
| Complete executable write | 1.373 | 1.113 |

## Standard whole-link benchmark

Six pairs ran the command below, alternating which build ran first and
giving each build a separate snapshot cache. The table gives the median of
the six reported direct link times in microseconds. The benchmark warms the
snapshot and output and times 31 repetitions per invocation.

```sh
COMPILER benchmark-link --only direct --kinds dynamic,static --cpus 2 --cache CACHE --runs 31
```

| Workers | Dynamic baseline | Dynamic modified | Static baseline | Static modified |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 18.65 | 18.80 | 296.90 | 294.15 |
| 2,000 | 94.85 | 93.05 | 378.85 | 376.40 |
| 102,400 | 7,169.95 | 7,231.45 | 8,106.80 | 8,148.65 |

The changes in whole-link medians ranged from 1.9% faster to 0.9% slower.
The archive contains the fixture, all 18 named-section timing logs and all 12
whole-link timing logs. Filenames identify the build (`base` or `new`) and
pair number. [Fixture and timing logs](samples.tar.gz)
