# Buster ELF linking speed, 1 December 2026

The measurements below cover the original patch on `a847fd0e6`. The pull request incorporates the vectorized target-binding checks added to `main` since then. [Measurements for PR #3898](pr-3898/README.md)

Median wall time for a complete `link-foreign` process on the Ryzen 7 9700X. Each row has 31 runs per build after three warm-ups. Buster's `time-runs` alternated build order within each pair. The second round ran the eight-core case first. Each series held the benchpress exclusive lock. CPU 2 ran the single-lane links. CPUs 0–7 are eight distinct physical cores and ran the eight-lane links.

| Input objects | Lanes | Round | Baseline | Updated | Wall time reduction |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 512 | 1 | 1 | 55.619 ms | 52.360 ms | 5.86% |
| 512 | 1 | 2 | 55.657 ms | 52.502 ms | 5.67% |
| 512 | 8 | 1 | 29.533 ms | 28.321 ms | 4.10% |
| 512 | 8 | 2 | 29.441 ms | 28.009 ms | 4.87% |
| 10 | 1 | 1 | 0.961 ms | 0.914 ms | 4.88% |

An independent 25-pair run with `link-foreign --time` measured the two affected phases on the 512-object input. Single-lane validation fell from 4.854 to 2.583 ms and COMDAT group selection from 0.633 to 0.003 ms. On eight lanes these fell from 1.635 to 0.518 ms and from 0.250 to 0.002 ms. The two tables of individual samples include process timings, hardware counters and phase timings. [Process samples](timings.tsv) · [Phase samples](phases.tsv)

## Reproduction

Both binaries used `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release`, Clang 23.1.4 and Linux 6.18.50-2-lts. The baseline was Buster commit `a847fd0e625358fe201e364f709a91a5545fdc18`. The updated source diff from `git diff --binary` had SHA-256 `b31eb17fc8d48bd3168e0c7a636c4839193a963c04ccfc040d266dfbeb476235`. The baseline and updated binaries had SHA-256 `7bf3196ff11a4540dafd0813214a816a0067e02ca4d40b026c69371202d949c1` and `1204692206369d5e3da9934ebfa5a972c2141f949cbaea1ee4082ce7974b2ef4`.

The baseline's `benchmark-link --only linkers --linkers link-foreign --kinds dynamic --runs 7 --cpus 2 --keep` generated the large fixture under `/tmp` using the default seed 1. The last of its three programs has 102,400 generated functions, 96,187,488 bytes of objects, 673,314 symbols and 1,332,809 relocations. For the smaller fixture, add `--functions 2000 --filler 8`. It has 1,338,960 bytes of objects, 7,226 symbols and 26,086 relocations.

Give `time-runs --runs 31 --warmups 3 --build baseline build/compiler.before --build changed build/compiler --list` the benchmark's dynamic PIE link command. Set `--lanes=1` or `--lanes=8` and pin the harness with `taskset -c 2` or `taskset -c 0-7`. Keep the same object files and output path for both binaries. The link command used `--hash-style=gnu --build-id --eh-frame-hdr -m elf_x86_64 -z now --no-gc-sections -pie -dynamic-linker /usr/lib/ld-linux-x86-64.so.2`, the system CRT and libraries, and the project's generated objects in numeric unit order.

Both updated outputs matched the baseline SHA-256 and printed the generator's expected output. The 512-object executable was 49,250,384 bytes with SHA-256 `be271202a2dcaa8a154b6a67e5ec36a4925e8b279e6db0f40740973f276637d8`. The 10-object executable was 627,584 bytes with SHA-256 `467b968d00bc60d7ca61480e733d25e4fa0508ce00a35c36ff7356c8d4a122e0`.
