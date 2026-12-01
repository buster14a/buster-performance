# Static byte-array compilation on the Ryzen 7 9700X

The compiler reduced the full RAD Debugger GUI compile from 87.955 to 82.436 ms. On the baseline compiler, `tape_cc_initializer` accounted for 49.89% of sampled user cycles for the four standalone RAD asset arrays. The change reads 16 integer/comma pairs at once and packs the values into 16 bytes. It returns control to the regular initializer parser at expressions, designators, out-of-range values and the end of the array. [Sampled functions](runs/profiles.tsv) · [Measured change](initializer.patch)

## End-to-end results

| Input | Units | Before ms | After ms | Change in median wall time |
| --- | ---: | ---: | ---: | ---: |
| RAD GUI | 1 | 87.955 | 82.436 | −6.27% |
| RAD metagen | 1 | 13.911 | 13.849 | −0.45% |
| RAD server | 1 | 15.167 | 15.161 | −0.04% |
| RAD radbin | 1 | 23.091 | 23.099 | +0.03% |
| RAD radlink | 1 | 26.698 | 26.717 | +0.07% |
| RAD assets alone | 1 | 11.003 | 5.552 | −49.54% |
| SQLite | 1 | 14.111 | 14.117 | +0.04% |
| Lua 5.4.8 | 33 | 47.649 | 47.645 | −0.01% |
| musl | 1,355 | 2,319.103 | 2,304.431 | −0.63% |

The five complete RAD rows compare `40feac9186403caace863f41a7f8b56d889760c8` with the previous lexer patch against that same build with the initializer patch. At the PR baseline, `ddae7c74509c33a66cd2b5f1576fd8f1213f0e78`, each complete RAD unit exits the tape path at the unused-value diagnostic, before and after the change. The assets, SQLite, Lua and musl rows compare the latter PR baseline with the initializer patch. [Previous lexer and frozen sources](../) · [Full RAD coverage at the PR baseline](runs/current-coverage.tsv)

All builds used the benchpress Release toolchain, Clang 23.1.4 with `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0`. One process compiled each translation unit on CPU 2. Buster's `time-runs` interleaved before and after at relative code offsets of 0, 256, 1,024 and 2,048 bytes. Each single-unit row uses its reported median of 44 measured compiles per build, eleven per placement after two warm-ups. The GUI improved at every placement, by 5.26–6.83% in wall time and 6.93–7.88% in user cycles. SQLite used 67.447 M user cycles after and 67.574 M before. [Single-unit readings and hardware counters](runs/) · [Compiler identities](runs/compiler-hashes.sha256)

For Lua and musl, the wall times are medians of 40 complete command-list runs per build on the benchmark filesystem, with hardware counters disabled. Each placement had two warm-up pairs and ten measured pairs. The starting build alternated between pairs. A second series collected user cycles and instructions under `perf stat`. Median paired instruction changes were −0.016% for Lua and −0.027% for musl. The controls support a repeatable reduction in SQLite instructions and broadly similar whole-list compile times for Lua and musl. [Lua wall times](runs/samples-lua-plain.tsv) · [musl wall times](runs/samples-musl-plain.tsv) · [Lua counters](runs/samples-lua.tsv) · [musl counters](runs/samples-musl.tsv)

Restricting the uninstrumented lists to objects with the `buster tape` producer gave 42.128 → 42.002 ms for Lua and 528.934 → 526.595 ms for musl. An independent tmpfs run used 24 balanced quartets after warming each quartet. Median wall times there were 52.655 → 47.251 ms for Lua and 2,263.839 → 2,263.505 ms for musl. Lua's apparent wall-time gain depended on the run conditions. [Lua tape-only](runs/samples-lua-tape-plain.tsv) · [musl tape-only](runs/samples-musl-tape-plain.tsv) · [Lua quartets](runs/quartets-lua.tsv) · [musl quartets](runs/quartets-musl.tsv)

## Correctness

All 33 Lua objects and all 1,355 musl objects matched byte for byte. Every listed compile succeeded. The tape writer produced 32 Lua objects and 1,064 musl objects. The driver produced the remaining objects through its fallback. The seven single-unit pairs also matched, including all five historical RAD units. Radlink's two comparison objects were built within the same second for its embedded `__TIME__`. The two standalone `-g` objects matched and `llvm-dwarfdump --verify` passed. [Corpus object hashes and producers](runs/corpus-objects.tsv) · [Single-unit object checks](runs/object-checks.txt)

The native tape cross-check passed 77 programs at four window sizes, 87 diagnostic refusals, both generated 1,500-function programs and 83 DWARF objects. Clang 23.1.4 returned the frozen byte-array test result of 113520 at `-O0`, `-O2` and with undefined-behavior sanitization. The differential checked 5,022 C files and passed its configured floor and ceiling. [Tape cross-check](runs/test-tape.log) · [Clang oracle](runs/clang-oracle.txt) · [Differential](runs/differential.txt)

The old SQLite instruction reference was 163,547,366. The native CI command measured 162,615,308 after the change, below its lower bound. An independent five-run measurement gave medians of 163,056,836 before and 162,614,854 after, a 0.271% reduction. With the new reference, the same CI command measured 162,615,327 and passed its existing ±0.5% band. [Original gate](runs/instruction-gate.txt) · [Independent before](runs/instructions-before-repeat.txt) · [Independent after](runs/instructions-after-repeat.txt) · [Updated gate](runs/instruction-gate-updated.txt)

## Reproduction

For RAD and SQLite, follow the parent record's single-unit build and `time-runs` commands using the two baselines above and this directory's `initializer.patch`. For complete RAD units, apply the parent `lexer.patch` to **both** builds first. The same 35,509,826 distinct source bytes enter the full GUI. [Frozen input and single-unit commands](../README.md#repeating-the-timings)

For the complete language and libc builds, the inputs are the published Lua 5.4.8 source archive (SHA-256 `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae`) and the 9700X's `preprocessor-391e729af658` corpus with the musl 1.2.5 tree vendored by Zig 0.14.1 and its generated x86-64 headers. The original musl file manifest hashes to `8c71308de163844b6dff01bd5a20414968d20ad35ea99e417d61a48ae454e353`. Each command keeps the original flags and working source paths. [Canonical inputs, list generation and C runlist driver](https://github.com/buster14a/buster-performance/tree/d6d73aff7672fc1587e51c7c9c5be4fcc35a762b/docs/measurements/compiler-comparison-2026-11-30/scripts)

On benchpress, put the two scripts below in a writable run directory with the four shifted Release executables under each of `shifts-pr-before/` and `shifts-pr-after/`. Build the canonical `scripts/runlist.c` with `cc -O2` as `runlist` in that directory. Set `TAPE_COMPARISON_DIR` to the canonical comparison directory containing `lists/{lua,musl}.buster-tape`. Set the host lock's owner, title and session or issue link. Run one command at a time. [List comparison script](scripts/measure-list) · [Balanced quartet script](scripts/measure-quartets)

```bash
for corpus in lua musl; do
    awk -F '\t' -v c="$corpus" '$1 == c {print $2 "\t" $3}' "$record/runs/corpus-objects.tsv" > "before-$corpus.producers"
    ./measure-list "$corpus-plain"
    ./measure-list "$corpus"
    ./measure-list "$corpus-tape-plain"
    ./measure-quartets "$corpus"
done
```

`record` is the absolute path of this measurement record. Negative round numbers in the paired TSVs mark warm-ups. The quartet script makes an untimed warm-up compile list and four timed lists per lock acquisition, alternates ABBA and BAAB order, and writes real objects to tmpfs.
