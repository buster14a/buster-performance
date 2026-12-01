# Initial ELF linker comparison against a847fd0e6

These runs measured the original candidate against the November checkout. Apply the archived diff to that baseline to reproduce its source. The pull request measurements used a newer baseline. [Original candidate patch](initial.patch) · [PR #3919 comparison](README.md)

The candidate records the first typed reference to an unresolved symbol during parallel input mapping. It also checks eight relocation fields at a time and updates the ownership bitmap once per word touched by an atom.

## Fresh-process link time

The 65,536-weak-symbol stress case fell from 599.6 ms to 14.4 ms with the default worker selection. A link of 512 generated objects used 9.2% and 9.9% fewer user CPU cycles with four workers in two comparisons. Its four-worker wall time fell by 6.2% and 2.7%. With one worker, wall time rose 5.7% in one comparison and fell 3.1% in the other. The 1,024-weak-symbol case also showed substantial variation across physical copies. All elapsed times below are per-process medians.

| Inputs | Workers | Comparison | Baseline ms | Candidate ms | Baseline control ms |
| --- | --- | --- | ---: | ---: | ---: |
| 65,536 typed weak references | Default (2) | 1 | 599.556 | 14.374 | 598.803 |
| 16,384 typed weak references | 4 | 1 | 25.330 | 2.732 | 25.144 |
| 1,024 typed weak references | 4 | 1 | 1.139 | 0.868 | 0.921 |
| 512 generated objects | 4 | 1 | 24.381 | 22.859 | 24.438 |
| 512 generated objects | 4 | 2 | 26.338 | 25.622 | 26.356 |
| 512 generated objects | 1 | 1 | 89.674 | 94.747 | 93.290 |
| 512 generated objects | 1 | 2 | 84.378 | 81.757 | 79.643 |

## Relocation validation

On the separate generated in-memory program, validation took 22% less time with one worker and 49% less with four. Each number is the median of 31 checks in an independent process.

| Workers | Baseline medians (ms) | Candidate medians (ms) |
| --- | ---: | ---: |
| 1 | 5.639, 5.648 | 4.395, 4.415 |
| 4 | 3.221, 3.220 | 1.618, 1.639 |

## Inputs and commands

The baseline is Buster commit `a847fd0e625358fe201e364f709a91a5545fdc18`. Both versions used the project Release build with `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release` and Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). The AMD Ryzen 7 9700X ran Linux 6.18.50-2-lts. Each benchmark held the project's exclusive host lock.

The full-process benchmark interleaved two physical copies of each binary and a control built from the same binary as the baseline. Each copy ran twice to warm up, then five times for the default 65,536-symbol case and nine times for every other case. Command timings used the same frozen inputs and a destination in the host's `/tmp`. The control measures variation from executable placement and system activity. The one-worker runs used CPU 2. The parallel runs had CPUs 2, 0, 1 and 3 available. The command with default worker selection chose two workers.

The two assembly files in this directory build a static executable that checks the first and last weak references resolve to zero. GNU assembler 2.47 produced the objects.

```sh
as -o weak-entry.o weak-entry.s
as --defsym count=65536 -o weak-65536.o weak-refs.s
taskset -c 2,0,1,3 ./candidate time-runs --warmups 2 --runs 5 --copies 2 --directory . \
    --build baseline ./baseline --build candidate ./candidate --build control ./baseline \
    --list link-foreign -static -e _start -o /tmp/linked-program weak-entry.o weak-65536.o
```

For 1,024 and 16,384 weak symbols, change the assembler count and add `--lanes=4` after `link-foreign`. For the generated program, produce the frozen inputs with the baseline command below. Supply the 512 `fl_generated_102400_u<N>.o` files in increasing numeric order. Their total size was 88,146,616 bytes. The two comparisons ran in worker-count order 4, 1, 1, 4. Every benchmark executable ran successfully. The generated program printed the output of the generator's verified reference executable.

```sh
./baseline benchmark-foreign-output --functions 1,2000,102400 --runs 5 --directory . --keep
```

The phase harness uses the defaults from `link_program_default_options` with 102,400 functions and 512 units. It checks 103,487 atoms and 1,331,286 relocations. It creates its inputs once, starts workers on CPUs 2, 0, 1 and 3, then takes 31 warm samples with `CLOCK_MONOTONIC_RAW` for one and four workers. The standalone binaries ran in baseline, candidate, candidate, baseline order. Build the harness against each source tree with the project's pinned Clang.

```sh
clang -O3 -march=znver5 -Isrc -Isrc/buster/compiler -fwrapv -funsigned-char \
    -fno-strict-aliasing -fno-stack-protector check-speed.c -pthread -lm -o check-speed
./check-speed 102400
```

[Fresh-process samples](process.tsv) and [validation samples](validation.tsv) retain the individual measurements. Each fresh-process sample gives the child process exit status, wall and CPU time, hardware counters and page faults.

## SHA-256 fingerprints

| Artifact | SHA-256 |
| --- | --- |
| Baseline linker | `f41ac457e5cc7aa7a56dd8e878e8efce5b3c8156a4fa5039823c6466f030eddd` |
| Combined candidate linker | `017c7a4a803bc1c0021b1704ce471f46777a701f604bf3bc8aa51c8a78b3411d` |
| Candidate link.c | `ea41b7717c056b6283316e9f2dbb0e187e21e9b1a20d6cdf71e50e9ff5f66633` |
| Candidate foreign_link.c | `d4ad6d996d711642baa1c57deb48a4e5b4684a43d3a686d5f15acbc72f7d9518` |
| Candidate foreign_link_lanes.c | `7889972619fefe43cf6132d74665193f30c0b99b46ecd7bd7f5fe40fc0181764` |
| Frozen 512 objects, SHA-256 over each lowercase hexadecimal digest plus newline, in input order | `f70768ffbac85e6c0ed39ecad757ddcc17d98a848692591cd2351be930256008` |
| weak-entry.o | `e3359564bc321b9ce3e05ffa3d89de9f9b915ca6587a2b37c4fb2a8ff097d44e` |
| weak-1024.o | `7cb666d7ce33933668635c53ca72fcf479e225cd343dfa383d587f9166ed16b3` |
| weak-16384.o | `9440241e32be7681d112e980bad9996e273c294762e2fcfd4cb8738d8199d770` |
| weak-65536.o | `460a6c5b93757e4cfaf58f6d600a87f04b1b8539a1b6a49f44a36c781f845b04` |
| 512-object executable, both builds and both worker counts | `a607de764f0df2c51cc70169a232c0bac9294b7011e3ae72572c18dea624b51e` |
| 65,536-weak-symbol executable, both builds | `406b8523384e61195f910deee0a360925b2976c763439045e030fefa7301639c` |
