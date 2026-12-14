# Scalar emitted-code certificate on frozen SQLite

[Buster PR #3710](https://github.com/buster14a/buster/pull/3710) compares main `a65eb9019c326c6b221304f3c32a6dfb0909df12` with `47ca90071`. Both binaries are Release builds with `BUSTER_HOST_ARCH=znver5` and the pinned Clang 23.1.4 toolchain. Five alternating pairs ran the canonical `benchmark-tier1-code-certificate` on the project Ryzen 7 9700X under its exclusive lock, pinned to CPU 2. The benchmark runs the lowerer, selector and emitted-code certificate on the frozen SQLite 3.53.2 amalgamation. Its flags, pinned predefines and input hash are in the scripts.

| Stage | Unit | Parent median | PR median | Median paired change |
| --- | --- | ---: | ---: | ---: |
| emit | ns / IR instruction | 224.60 | 225.19 | +0.26% |
| emit | cycles / IR instruction | 1,244.52 | 1,247.02 | +0.22% |
| emit | retired instructions / IR instruction | 3,169.75 | 3,169.75 | +0.00% |
| decode | ns / IR instruction | 107.07 | 99.95 | -6.59% |
| decode | cycles / IR instruction | 593.51 | 553.95 | -6.58% |
| decode | retired instructions / IR instruction | 1,419.94 | 1,337.69 | -5.79% |
| check | ns / IR instruction | 77.86 | 77.97 | -0.22% |
| check | cycles / IR instruction | 431.37 | 432.17 | -0.23% |
| check | retired instructions / IR instruction | 1,952.99 | 1,952.99 | +0.00% |
| certify | ns / IR instruction | 180.62 | 173.37 | -3.73% |
| certify | cycles / IR instruction | 1,001.32 | 960.70 | -3.75% |
| certify | retired instructions / IR instruction | 3,373.51 | 3,291.26 | -2.44% |

All ten runs report 2,109 certified functions, 352,601 IR instructions, 177,088 emitted records, 150,535 sources and 420,204 facts. The independent checker reads 12,230,330 and writes 10,055,527 location units in every run. The native differential pipeline passed 6,172 checks, with 1,088 native and 1,088 Clang results. Its mutation counts and the 261,143-check emitter output are included.

The separate `--only decode` sampling profiles use user cycles at 999 Hz and include the benchmark's preparatory compile. The parent and candidate attribute 3.70% and 2.39% of samples to `tier1_cert_emitted_originals` and 30.21% and 30.31% to `tier1_certificate_emitted_records`. Instruction-field validation accounts for 3.79% and 3.89% respectively in `instruction_is_valid.buster_split`. On both builds that field validation precedes canonicalization. The profiles include the raw perf captures and symbolized reports.

The issue's pre-#1284 baseline recorded 101.10 ns for decode and 172.41 ns for certification on 2,103 functions. Current check and coverage include 2,109 functions and independent record-field validation added since that historical revision. The paired table compares identical present-day coverage. The effect columns add two bytes of temporary opmask storage per emitted record. Compiler operation outside emitted-code certification is outside the timed experiment.
