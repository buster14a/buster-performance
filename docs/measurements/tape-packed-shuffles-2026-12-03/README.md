# Packed four-word vector shuffles in the tape compiler

The tape compiler emitted a zeroed temporary and four pairs of scalar loads and stores for every defined four-word `__builtin_shufflevector`. Across all 4,096 selectors, the new compiler produced smaller functions in every case. Two selectors preserve their input order and require no shuffle instruction, 1,026 take one and 3,068 take two. [Compiler change](https://github.com/buster14a/buster/commit/42cdcbc5354607ad4083b42ddf32b1942efa81b2)

| All 4,096 function symbols | Base | Candidate |
| --- | ---: | ---: |
| Total symbol bytes excluding alignment padding | 405,504 | 348,632 |
| Total disassembled instructions within the symbols | 102,400 | 92,154 |

`selectors.tsv` lists each selector, its four indices, both instruction counts and symbol sizes, and the SSE instructions emitted. Every selector passed 24 trials against a scalar lane-selection oracle on each revision. Inputs included all 16 byte alignments, signed zero, NaN payloads, infinities, random word patterns, and output overlapping either input.

The stock Clang 23.1.4 `_MM_TRANSPOSE4_PS` macro makes eight calls to four intrinsic helpers. The two unpack helpers each went from 90 to 73 bytes, and the two move helpers each went from 90 to 74. Each went from 23 instructions to 20. The containing `transpose_batch` function retained its own 822-byte body. A red/blue channel permutation went from 151 to 124 bytes and from 37 instructions to 32. A vector-copy control produced a byte-identical object. `functions.tsv` contains the symbol-level results.

A client of `glm_mat4_transpose_to` from cglm 0.9.6 used Buster’s existing full fallback on both revisions. Its objects matched byte for byte with SHA-256 `980e4971ba9901b847493b8fb479bda00e29de016bcaddcc440488b1677d4305`. Only the stock header and the two tape loops above are counted as tape workloads. [cglm source revision](https://github.com/recp/cglm/tree/144d1e7c29b3b0c6dede7917a0476cc95248559c)

## Replay

Use compiler checkouts `a86d7d8aaef9a7c14763f084865cd48491c21cd7` and `42cdcbc5354607ad4083b42ddf32b1942efa81b2`. For the correctness and code-count comparisons, build each with `BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3`. Use the same source and working paths. Set `cc` to the pinned Clang 23.1.4 and `corpus` to the root produced by `tools/ci/fetch-corpus.sh`. From a writable copy of this directory, use Bash and set `base` and `head` to the two absolute compiler paths.

```sh
"$cc" -O2 generate-selectors.c -o generate-selectors
./generate-selectors kernels > selectors.c
./generate-selectors oracle > selector-table.h
"$cc" -O2 -c oracle.c -o oracle.o
flags=(--lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt"
       --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
       -isystem "$corpus/headers/usr/lib/clang/23/include"
       -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include" --tape -c)
for side in base head
do
    compiler=${!side}
    "$compiler" "${flags[@]}" "$PWD/selectors.c" -o "selectors-$side.o"
    readelf -p .comment "selectors-$side.o"
    "$cc" -no-pie oracle.o "selectors-$side.o" -o "oracle-$side"
    "./oracle-$side"
    for name in matrices swizzle copy
    do
        case $name in matrices) work=0;; swizzle) work=1;; copy) work=2;; esac
        "$compiler" "${flags[@]}" "$PWD/$name.c" -o "$name-$side.o"
        "$cc" -O2 -DWORK="$work" -c drive.c -o "$name-driver.o"
        "$cc" -no-pie "$name-driver.o" "$name-$side.o" -o "$name-$side"
        "./$name-$side"
    done
done
```

`nm -S --format=posix` gives each symbol’s starting address and size. Count disassembly lines from `objdump -d -M intel --no-show-raw-insn` inside that half-open address range to exclude alignment NOPs. The driver checks every output word against its independent expected source position after 513 passes, then prints its digest. The matrix, channel and copy digests are `d7ea549e193aacd9`, `1bef6eae787fb73d` and `a1c9f938fa79f509`.

The compiler lowering, regression and workloads are original work from this session. The matrix client invokes `_MM_TRANSPOSE4_PS` from the pinned Clang header under Apache-2.0 WITH LLVM-exception. [LLVM source](https://github.com/llvm/llvm-project/blob/7a941dfb2877a0b8cf30323fefa85ad019e0b0f5/clang/lib/Headers/xmmintrin.h)

## Locked Ryzen 7 9700X

The generated matrix transpose ran 2.18× as fast and the red/blue channel permutation ran 3.60× as fast. Every candidate run of both shuffle workloads finished faster than every base and base-copy run. All 117 invocations verified all 16,384 output words. The copy kernel objects were byte-identical. The two linked copy executables had the same program headers and matching bytes in every section except `.strtab`, where the linker recorded the different input object filenames.

| Workload | Base median (ms) | Candidate median (ms) | Base-copy median (ms) | Base user instructions | Candidate user instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Clang header matrix transpose | 24.206 | 11.103 | 24.164 | 174,536,528.5 | 161,929,027.0 |
| Red/blue channel permutation | 7.408 | 2.059 | 7.411 | 59,493,160.0 | 48,986,916.0 |
| Vector copy control | 1.727 | 1.728 | 1.723 | 31,972,131.0 | 31,972,131.0 |

Buster compiled the kernels with the same frozen flags shown above, using `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release --jobs 8` for each compiler. Clang 23.1.4 compiled each verification driver once at `-O2` and linked the common driver with each generated kernel using `-no-pie`. A byte-identical copy of the base executable served as a third build. Each program starts with 1,024 matrices or 4,096 four-word vectors and performs 513 passes.

Each native build, link and timed execution separately acquired the project’s shared host lock. The host was `benchpress`, AMD Ryzen 7 9700X, Linux 6.18.50-2-lts, CPU 2, performance governor, Linux perf 7.2.9-1. After one warmup per binary, the six orders BHC, HCB, CBH, BCH, HBC and CHB ran twice. The table gives the median of the 12 measured observations per binary. B is base, H is candidate and C is the base copy. The timer used `CLOCK_MONOTONIC_RAW` from fork to `wait4`. `perf stat` monitored the timer and its child, so counters include the common launcher.

[Sample results and hardware counters](benchpress/samples.tsv) · [Compiler, input, driver, object and executable hashes](benchpress/artifacts.tsv) · [Raw perf and timer output](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Timer source](benchpress/timed-child.c)

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
