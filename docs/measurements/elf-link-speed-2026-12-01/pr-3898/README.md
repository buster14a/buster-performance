# ELF linker measurements for PR #3898

Both builds linked the same 512 object files into a dynamic PIE on the Ryzen 7 9700X. The fixture has 102,400 generated functions, 673,314 symbols and 1,332,809 relocations. The baseline was main at `afa8c98675` and the candidate was the pull request head at `e880484b6e`. [Source comparison](https://github.com/buster14a/buster/compare/afa8c986754ca747fa083415cfc31743a6497079...e880484b6efb087ef9660457dca128f3ea53e7cb)

| Physical cores | Round | Baseline median | PR median | Wall time change | User cycle change |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 1 | 56.305 ms | 55.418 ms | -1.58% | -2.32% |
| 1 | 2 | 57.965 ms | 57.037 ms | -1.60% | -2.35% |
| 8 | 1 | 33.369 ms | 32.179 ms | -3.57% | -10.50% |
| 8 | 2 | 33.332 ms | 32.150 ms | -3.55% | -9.95% |

Each row contains 31 paired fresh-process links with alternating build order after three warm-ups per build. Both executables passed the SHA-256 comparison and produced the generator’s expected stdout. The 49,250,384-byte output had SHA-256 `be271202a2dcaa8a154b6a67e5ec36a4925e8b279e6db0f40740973f276637d8`. [Individual measurements](timings.tsv)

## Reproduction

Build each revision with Clang 23.1.4 using `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release`. Save the main binary as `build/compiler.before` and the PR binary as `build/compiler`. Their SHA-256 values were `822456caa07230d7c04e2157de26e963d7f6007d63e3cf3ce8a3084e8dd9a34c` and `e559f9650507b77312df8459b628186f551a9b391f14f2fe6500521e428879d1` respectively.

Generate the frozen input with `build/compiler.before benchmark-link --functions 102400 --filler 64 --linkers link-foreign --only linkers --kinds dynamic --runs 3 --cpus 2 --directory "$PWD/build/fixtures" --cache build/bench-cache --keep` after creating `build/fixtures`. Use the fixture directory printed by the command. From there run `sha256sum "$PWD/link-foreign" > baseline.sha256` once to save the reference hash.

From the build checkout, run `taskset -c 2 bash PATH_TO_COMPARE/compare.sh FIXTURE 1` for the one-core case and `taskset -c 0-7 bash PATH_TO_COMPARE/compare.sh FIXTURE 8` for eight physical cores. The first round ran one core first. The second ran eight cores first. Each measurement held the project’s shared benchpress lock. The input objects and output executable were on the host’s disk-backed filesystem, and both builds used the default page policy. [Comparison script](compare.sh)
