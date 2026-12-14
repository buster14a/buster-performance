# GNU assembler forward alias chains

On a chain of 16,384 forward GNU assembly symbol aliases, Buster combined addends 134,209,536 times at the base and 55,899 times with forward-path shortening. Both assemblers emitted the same object. Three musl source files whose GCC assembly uses only direct aliases required zero combinations at either revision. [Compiler change](https://github.com/buster14a/buster/commit/104bdf51a74c4227557e1b1df98ed1ca1f6754ef)

The comparison used the standalone assembler from Buster revisions `bcb74f73a362cc453ad5cb1e9c1c168176a3874e` and `104bdf51a74c4227557e1b1df98ed1ca1f6754ef`. Both were vector Debug builds with the repository's pinned Clang 23.1.4. The counts measure work in `asm_resolve_aliases`.

## Reproduction

1. Create separate Buster checkouts at the two revisions above. Set `base` and `head` to their absolute paths and `records` to the absolute path of this directory.
2. Build each with `BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3`. Generate the representative inputs and exercise the uninstrumented assembler as shown below. Both revisions must use the same input file for each comparison.
3. In each checkout, apply the corresponding counter patch with `git apply "$records/base-counters.patch"` or `git apply "$records/head-counters.patch"`, rebuild and repeat the assemblies. Standard error records each original walk step and each extra step spent shortening an intermediate edge. Each step combines two signed addends. The totals in `alias-counts.tsv` include both kinds of work. The object digest is common to the instrumented and uninstrumented builds at both revisions.

~~~sh
cc -std=c11 -O2 -Wall -Wextra -Werror "$records/chain-input.c" -o chain-input
cc -c "$records/check-addresses.c" -o check-addresses.o
for n in 256 4096 16384
do
    seq 0 "$((n - 1))" | ./chain-input "$n" > "forward-$n.s"
done
seq 4095 -1 0 | ./chain-input 4096 > backward-4096.s
./chain-input 4096 < "$records/shuffled-4096.txt" > shuffled-4096.s
for src in forward-256 forward-4096 forward-16384 backward-4096 shuffled-4096
do
    "$base/build/compiler" assemble -o "$src.base.o" "$src.s"
    "$head/build/compiler" assemble -o "$src.head.o" "$src.s"
    cmp "$src.base.o" "$src.head.o" && sha256sum "$src.head.o"
    cc -no-pie check-addresses.o "$src.head.o" -o check-addresses && ./check-addresses
done
~~~

Each alias points to the next symbol and contributes a repeating +3, −2, 0 addend. Only the order of the `.globl` declarations changes between the three 4,096-symbol inputs. The shuffled order is recorded verbatim. The emitted address table references every alias and the linked checker compares every address against an independently computed suffix sum.

The three real-source controls are `src/stdlib/strtol.c`, `src/legacy/utmpx.c` and `src/process/fork.c` from the frozen musl corpus. GCC 14.2.0 emitted 6, 9 and 18 `.set` directives respectively. Fetch the corpus with the compiler checkout’s `tools/ci/fetch-corpus.sh`. Set `corpus` to the absolute destination and `src` to each relative C source in turn.

~~~sh
musl="$corpus/libc/musl"
gen="$corpus/musl-generated/obj"
gcc -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$gen/src/internal" \
    -I "$musl/src/include" -I "$musl/src/internal" -I "$gen/include" -I "$musl/include" \
    -O2 -fPIC -S "$musl/$src" -o control.s
~~~

In addition to these inputs, 42 seeded forward-edge graphs with shuffled declarations supplied object and linked-address comparisons. Across all 47 generated inputs the complete Buster objects matched. Base, candidate and selected GNU as outputs contributed 73,043 linked address checks. An additional 256 graphs varied symbol order, type, size, binding, cycles and terminal definitions. They produced 173 byte-identical objects and 83 identical diagnostics. Nine explicit cases preserved the existing outcome on cycles, section and external symbols, common symbols, constants, TLS and wide addends.

## Whole-process work

Buster's `compile-count` reader also summed Clang's source-region execution counters across each complete invocation of `compiler assemble`. The 16,384-forward-alias input went from 696,873,445 to 26,058,595 executions, a 96.26% reduction. The shuffled 4,096-alias input went from 8,363,225 to 8,236,923, a 1.51% reduction. The reverse-order input and all three musl controls had matching counts. `process-counts.tsv` includes the three individual runs for each input and revision. All 48 output objects matched their uninstrumented counterpart.

Use clean checkouts without the resolver counter patches for this comparison. The following example counts the forward chain. Repeat for each input and use a fresh directory for each replay. Set `src` to the absolute path of the assembly input.

~~~sh
cc -std=c11 -O2 "$head/tools/ci/compile-count.c" -o profile-sum
for tree in "$base" "$head"
do
    BUSTER_HOST_ARCH=vector "$tree/tools/ci/compile-count.sh" build "$tree" "$tree/build/alias-profile"
    for run in 1 2 3
    do
        prof="$tree/build/alias-profile/forward-16384-$run.profraw"
        LLVM_PROFILE_FILE="$prof" "$tree/build/alias-profile/compiler" assemble -o "$tree/build/alias-profile/chain.o" "$src"
        ./profile-sum sum "$prof"
    done
done
~~~

Both normal and ASan/UBSan/bounds candidate builds passed `test-assembler --cross-check` against GNU as 2.47 with 1,974,427 successful checks. This includes 160 GCC and Clang generated assembly programs that assembled, linked and ran.

## Locked Ryzen 7 9700X

On the forward chain, the whole assembler invocation ran 32.7× as fast and retired 90.47% fewer user instructions. Each of the six candidate runs was faster than every measured base or control run. All three workloads produced byte-identical objects across every side.

| Workload | Base median (ms) | Candidate median (ms) | Identical base copy (ms) | All samples |
| --- | ---: | ---: | ---: | --- |
| 16,384 forward aliases | 341.978 | 10.472 | 336.093 | [Receipt](benchpress/forward-16384-wall/README.md) |
| 4,096 shuffled aliases | 3.385 | 3.278 | 3.339 | [Receipt](benchpress/shuffled-4096-1/README.md) |
| GCC assembly from musl strtol.c | 0.713 | 0.723 | 0.719 | [Receipt](benchpress/strtol-gcc/README.md) |

The shuffled workload retired 0.52% fewer user instructions. One base wall-time sample was substantially shorter than its charged CPU time, so the table includes all samples and supports no precise small wall-time claim for this case. The direct-alias musl control showed overlapping wall ranges and about 0.51% more user instructions on the candidate. The large forward-chain gain is specific to long alias chains.

Each row includes one warmup per binary and six measured runs per binary in balanced order. Each invocation separately acquired the host lock. Each receipt links the result to exact input and build hashes, raw hardware counters, output checks and host load.

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
