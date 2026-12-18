# Version 3's edits on a real buster tree

Before pinning version 3 (buster#5400), `edits.sh` applied each nightly case's edit by hand to buster main at
d4486ac3 (the merge of buster#5402), in a cloud container (4 CPUs, Ubuntu clang and LLD 23.1.8, Ninja 1.11.1,
CMake 3.28.3), configured as `run.sh`'s `configure` configures it but with `BUSTER_HOST_ARCH=native`. It
records the observer's counts for each edit and its restoration, and the executable's SHA-256 prefix.
This checks the edit targets and the expected command topology only: the container's times are no evidence, and
it runs none of `run.sh`'s preparation, lock or sealing (`test.sh` qualifies those on its synthetic graph).

The container's `ld.lld --version` says "Ubuntu LLD", which buster's settings don't take for lld, so that tree
had no start order and generated-input changed nothing. `edits-lld.sh` reran generated-input, link-input and
build-option with `ld.lld` (a wrapper that prints the version as the 9700X's toolchain does) first on PATH.

| Case | Compiles | Links | Post-links | Output check | Restored digest |
| --- | ---: | ---: | ---: | --- | --- |
| no-op | 0 | 0 | 0 | same digest | yes |
| leaf (`floors_benchmark.c`) | 1 | 1 | 1 | marker in the executable | yes |
| shared-header (`host_isa.h`) | 19 | 1 | 1 | marker | yes |
| unit-private (`import_test.c`) | 1 | 1 | 1 | marker | yes |
| unit-shared (`test_process.c`, two units and their parallel parts) | 11 | 1 | 1 | marker | yes |
| generated-input | 0 | 1 | 1 | `arena_limits_fix` before `lane_threads_report` in start-order.ld, new digest | yes |
| link-input | 0 | 1 | 1 | absolute symbol in the executable | yes |
| build-option (`BUSTER_DEBUG_INFO=1`) | 19 | 1 | 1 | `.debug_info` in the executable | yes |

The executable ran `--help` afterwards. The outputs are `edits.out` and `edits-lld.out`.
