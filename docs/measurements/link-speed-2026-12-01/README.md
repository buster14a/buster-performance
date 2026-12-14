# Parallel ELF symbol mapping on the Ryzen 7 9700X

Buster PR #3919 keeps the first typed reference's global ordinal and reads its type directly. The baseline already validates relocations in batches and walks each winning object's symbol table at most once to recover unresolved symbol types. [PR #3919](https://github.com/buster14a/buster/pull/3919) · [Baseline 18f6be70c](https://github.com/buster14a/buster/commit/18f6be70c481a07ceaa4bf20ebbf283164c51a0e) · [Candidate a2e37a697](https://github.com/buster14a/buster/commit/a2e37a69752590d8e721ebac7b5463f5d8857d2d)

Symbol mapping took 21–24% less time when a single weak reference followed 65,536 definitions. With 16,384 or 65,536 typed weak references, mapping took 4–8% less time. The 512-object program's whole-link median rose 3.4% in one comparison and 0.1% in the other. All four workloads produced byte-identical executables across builds and ran successfully.

| Input | Workers | Comparison | Mapping, main (ms) | Mapping, PR (ms) | Whole link, main (ms) | Whole link, PR (ms) | Whole link, main control (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 65,536 typed weak references | Default (2) | 1 | 0.311 | 0.298 | 6.445 | 6.444 | 6.384 |
| 65,536 typed weak references | Default (2) | 2 | 0.311 | 0.299 | 6.277 | 6.111 | 6.280 |
| 16,384 typed weak references | 4 | 1 | 0.078 | 0.072 | 1.665 | 1.655 | 1.673 |
| 16,384 typed weak references | 4 | 2 | 0.077 | 0.072 | 1.614 | 1.589 | 1.618 |
| 512 generated objects | 4 | 1 | 0.207 | 0.210 | 23.664 | 24.477 | 23.451 |
| 512 generated objects | 4 | 2 | 0.206 | 0.207 | 23.509 | 23.524 | 23.352 |
| One typed weak after 65,536 definitions | 4 | 1 | 0.102 | 0.081 | 4.429 | 4.327 | 4.332 |
| One typed weak after 65,536 definitions | 4 | 2 | 0.106 | 0.081 | 4.409 | 4.400 | 4.408 |

## Method

The Ryzen 7 9700X ran Linux 6.18.50-2-lts and the project toolchain's Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). Build each revision with `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release`. All timings held the project’s exclusive lock. The process affinity allowed CPUs 2, 0, 1 and 3. Linked outputs were on tmpfs.

For each mapping median, the two builds ran in alternating order for three warm-ups and 21 measured pairs. The `maps` field comes from `link-foreign --time`. For each whole-link median, `time-runs` interleaved two physical copies of each build and two copies of the baseline control. Each copy ran three warm-ups and 13 measured links. The phase and whole-process samples came from separate invocations. [Mapping samples](pr-phase.tsv) · [Fresh-process samples](pr-process.tsv)

GNU assembler 2.47 built the weak-reference fixtures. The 16,384-symbol and sparse cases used `--lanes=4`. The 65,536-symbol case used default worker selection. Reproduce the sparse case from the evidence directory with the two linker binaries named `base` and `candidate`.

```sh
as -o weak-entry.o weak-entry.s
as --defsym count=65536 -o sparse-65536.o sparse-refs.s
taskset -c 2,0,1,3 ./candidate time-runs --warmups 3 --runs 13 --copies 2 --directory . \
    --build base ./base --build candidate ./candidate --build control ./base \
    --list link-foreign -static -e _start -o /tmp/pr3919-linked --lanes=4 weak-entry.o sparse-65536.o
```

For the dense weak-reference cases assemble `weak-refs.s` with the corresponding count. For the 512-object program use the frozen inputs from the initial comparison in numeric order and `--lanes=4`. The earlier report includes the input-generation command, per-input fingerprints and the original measurements on the November checkout. [Initial comparison and input fingerprints](initial-comparison.md)

| SHA-256 | Artifact |
| --- | --- |
| `b669f0a024068ed9a6f266ecc6548592bf8f3d07fec2bf722963f8783ffd4e26` | Main linker |
| `ced828a93c8554e9568ecedd2a78c914fc8ca0f6aa92dbbd43819123e9d2672a` | PR linker |
| `bca8707219269569a4b245f0f291bfb19d4ab55849c25221da6d92eabd287bdf` | Sparse input object |
| `203c409170cdbbe14634a10dc0625c0836935f9bae6a2c18eca2d92204c47d4d` | Sparse executable |
| `06cebe38e27193a7ce8bb6cd8a50f4fceeb8541bc58cd951f1492b748a350d14` | 16,384-weak-symbol executable |
| `406b8523384e61195f910deee0a360925b2976c763439045e030fefa7301639c` | 65,536-weak-symbol executable |
| `a607de764f0df2c51cc70169a232c0bac9294b7011e3ae72572c18dea624b51e` | 512-object executable |
