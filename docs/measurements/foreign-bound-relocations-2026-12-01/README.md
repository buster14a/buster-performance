# Lookup of relocations for merged ELF sections

Buster’s `link-foreign` linked SQLite with Clang’s 1,532 per-function patch-site sections in 1.382 ms on the PR revision, down from 6.549 ms with default lane selection. A generated input with 16,384 such sections linked 70.50× faster. Ordinary SQLite measured 1.088 ms before and 1.125 ms after. [Compiler PR #3887](https://github.com/buster14a/buster/pull/3887)

The previous linker repeatedly searched every bound section for each relocation table and every relocation table for each bound section. The revised linker indexes each participating object’s relocation headers by their target section and saves the matching header on the input section. Both the serial and parallel import paths identify a merged section through its atom. Each relocation contributes once to the capacity estimate.

## PR revision

Median whole-process link times in milliseconds on the project’s Ryzen 7 9700X. The base and PR used the same Clang 23.1.4 native Release build configuration, compiled input objects, host lock and interleaved timing protocol as the original comparison below. [PR base source](https://github.com/buster14a/buster/commit/7edaaff1a9cf643d0f192e868786ce2f71f0061d) · [PR head source](https://github.com/buster14a/buster/commit/cc32f255ebe30254fb694326e22668d67841a124) · [Raw samples](pr-samples.tsv) · [Executable digests](pr-sha256.txt) · [Host load](pr-host-load.txt)

| Workload | Default before | Default after | Speedup | One lane before | One lane after | Speedup |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite 3.53.2, ordinary | 1.088 | 1.125 | 0.97× | 0.932 | 0.926 | 1.01× |
| SQLite 3.53.2, 1,532 patch sites | 6.549 | 1.382 | 4.74× | 6.336 | 1.166 | 5.43× |
| Generated, 2,048 patch sites | 5.483 | 1.126 | 4.87× | 4.889 | 0.814 | 6.01× |
| Generated, 8,192 patch sites | 69.746 | 2.813 | 24.79× | 67.016 | 2.188 | 30.63× |
| Generated, 16,384 patch sites | 343.193 | 4.868 | 70.50× | 287.600 | 4.398 | 65.39× |

Median retired instructions for the 16,384-site default link fell from 7.74 billion to 77.5 million. All 420 timed invocations exited successfully. For each of the five workloads, PR builds at default, 1, 2 and 8 lanes produced byte-identical executables to the base. Each executable and its lld reference passed the runtime checks described below. The PR head passed `test-foreign --cross-check` (including 183 section-bound checks), `test-foreign-corpus` (364 checks), `test-import --cross-check`, `test-link` and `test-executable`.

## Original whole-process link timings

Median milliseconds on the project’s Ryzen 7 9700X. Each row uses the same compiled input objects in both builds.

| Workload | Default before | Default after | Speedup | One lane before | One lane after | Speedup |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite 3.53.2, ordinary | 1.300 | 1.221 | 1.06× | 0.962 | 0.962 | 1.00× |
| SQLite 3.53.2, 1,532 patch sites | 6.958 | 1.597 | 4.36× | 6.610 | 1.219 | 5.42× |
| Generated, 2,048 patch sites | 5.636 | 1.215 | 4.64× | 5.126 | 0.855 | 6.00× |
| Generated, 8,192 patch sites | 77.108 | 3.050 | 25.28× | 73.573 | 2.306 | 31.91× |
| Generated, 16,384 patch sites | 363.363 | 4.928 | 73.73× | 309.277 | 4.670 | 66.23× |

`time-runs` launched fresh linker processes for three warm-ups per build followed by 21 interleaved runs per build. Each comparison took the shared host lock. Page-cache-warm inputs and successive outputs on tmpfs represent repeated links. Default selection used the host’s available CPUs. The single-lane runs used `--lanes=1` on CPU 2. Both compilers used the project’s native Release build with Clang 23.1.4 on Linux 6.18.50. The changed source files, binaries and inputs have recorded SHA-256 digests. [Baseline source](https://github.com/buster14a/buster/commit/a847fd0e625358fe201e364f709a91a5545fdc18) · [Optimized source](https://github.com/buster14a/buster/commit/f4bf94a2a8fa74213ca0fe8a4061ba8517315db5) · [Samples](samples.tsv) · [Digests](sha256.txt) · [Host load](host-load.txt)

Clang 23.1.1 built SQLite at `-O2 -fPIC -ffunction-sections -fdata-sections` with `SQLITE_THREADSAFE=0` and `SQLITE_OMIT_LOAD_EXTENSION`. The instrumented version also used `-fpatchable-function-entry=2`. Its caller referred to `__start___patchable_function_entries` and `__stop___patchable_function_entries`. The generated C inputs placed one leaf function and its registration entry in each corresponding input section. GCC 16.2.1 supplied the startup object and system library paths for the dynamic PIE links.

## Correctness

For each workload the baseline output matched the revised output byte for byte with default selection and with 1, 2 and 8 lanes. Each output and its independent lld 23.1.1 reference ran successfully. SQLite returned 5,050 for its recursive sum, and the instrumented build checked the instructions at every registered patch site. The generated program called every function through the table and checked its result in order. All 420 timed invocations exited successfully. The reproduction script rebuilt all 11 input objects byte for byte.

## Reproduction

Build both source trees with `./build.sh --config Release` under the 9700X lock. Supply their executable paths as `BEFORE` and `AFTER`, the SQLite 3.53.2 amalgamation directory as `SQLITE`, a fresh input directory as `INPUTS`, and this record’s directory as `RECORD`. With the project’s `EXCLUSIVE_OWNER`, `EXCLUSIVE_TITLE` and `EXCLUSIVE_LINK` set for the session, run the following on the host. [Reproduction script](reproduce.sh)

```bash
lock=~/buster-fast-bench/exclusive.sh
"$lock" "$RECORD/reproduce.sh" inputs "$INPUTS" "$SQLITE"
for workload in plain sites 2048 8192 16384; do
    "$lock" "$RECORD/reproduce.sh" check "$INPUTS" "$BEFORE" "$AFTER" "$workload"
    for mode in default single; do
        "$lock" "$RECORD/reproduce.sh" time "$INPUTS" "$BEFORE" "$AFTER" "$workload" "$mode"
    done
done
```
