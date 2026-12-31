# SPMD S2 after source review

[Buster #6586](https://github.com/buster14a/buster/pull/6586) at `982e54904f053de037dc3b62e1f0dd903befb2d7` has merge base `5314f69e880d337dabe4587f6babb21209ba233b`. The additional integration check used main `f76995792952c7bd3fd0cc9cb8de23e4b2696b4f` and the same PR head. Its tree was `d861503a50b2d465ce24daca3444f2b2713c3678`.

## Driver builds and generated objects

- [Strict comparison](same-code.txt) of buster-cc and buster-cxx at the merge base and PR head found both linked files byte-identical. Each pair has the same SHA-256 and the same placement of every hot function. Of the three compiler drivers only buster-opt changes.
- The [merge base and PR head](runtime.txt) and [main and trial merge](runtime-join.txt) each gave 74 byte-identical object pairs, all compiler exits zero. These are SQLite and its speedtest1, 34 Lua sources and radbin at -O2 with and without --wf-opt. [File hashes](sha256.txt) include the drivers. The sweep names the optimizing driver buster-cc under each pad.
- The [SPMD gate](spmd-gate.txt) ran natively on the trial merge, with the release drivers, Clang 23.1.4 and the unmodified wf_gate_spmd from src/tests/compiler/gates.c. It checked the diagnostics, vector results and serial fallback. The host supports x86-64-v4.
- The [optimizer gate](optimizer-gate.txt) passed on the same tree with `wf_gates --only opt --arch vector`. The first attempts lacked development headers. The successful run exposed the pinned Clang headers at /usr/lib/clang/23 and used Debian FreeType, X11 and GL headers through pkg-config.

For the compiler tests use Buster tools from `f76995792`, the pinned Clang 23.1.4, and inputs from `fetch-pinned wavefront`. Build the integration drivers with the znver5 host flags and their respective compile and link lines in src/buster/app/drivers.flags. Run [samerun.sh](../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh) with the two p0 drivers or the two integration drivers, the inputs directory, and [SQLite 3.53.2 speedtest1.c](https://github.com/sqlite/sqlite/blob/version-3.53.2/test/speedtest1.c). The cloud host lacked Clang's headers under /usr/lib/clang, so both calls in the script included `-isystem "$(clang -print-resource-dir)/include"`. The initial attempt without that path failed to compile and provided no comparisons.

## Loop performance on the Ryzen 7 9700X

The [earlier record](../spmd-s2-2026-12-27/) gave the width rule. Six Buster objects and eight executables differed from that record, so the trial merge was timed afresh. Its eight objects, eight executables and six width reports [all matched the PR head](kernels/compare-head.txt). See the [new hashes](kernels/sha256.txt) and [results](kernels/report.txt).

Across axpy, clamp and the byte sum, the largest default ratio of cycles to Clang was 1.0822 for znver5 and 0.7708 for x86-64-v4. Both passed 1.10. For axpy and clamp on znver5 the largest ratio was 1.5496 with one register and 1.0824 with two. The two-register choice still holds. Clang kept the two dot products serial.

Run [build.sh](../spmd-s2-2026-12-27/build.sh) from the earlier record at buster-performance `2c07091b7d8bbf8008e265c8a08c303e6545f296` with BUSTER set to the absolute path of the optimizing driver. Both targets ran all correctness checks. On benchpress, after verifying the hashes, each target and pad ran separately through exclusive.sh with timeout 110 and taskset -c 2 as in the [original protocol](../spmd-s2-2026-12-27/#reproducing-the-loop-measurements). [report.py](../spmd-s2-2026-12-27/report.py) checked 2,016 observations from [znver5](kernels/znver5.tsv) and [x86-64-v4](kernels/x86-64-v4.tsv). Each row uses the geometric mean across four placements of nine-round medians.

## Optimizer throughput

The [manifest](opt/manifest) and [build log](opt/build.txt) identify the two revisions, the 16 drivers and the tools. Each side achieved eight distinct page offsets for all ten tracked functions. Function addresses changed between revisions. The full sweep covers all eight corpora at all eight placements.

```sh
build/same-code --strict --file revisions build/unchanged 5314f69e8 982e54904 buster-cc buster-cxx
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk \
    build/wf_bench --sweep build build/opt /workspace/wf-inputs 982e54904
build/wf_bench --sweep send build/opt codex6586 'SPMD S2 Opt throughput PR 6586' https://github.com/buster14a/buster/pull/6586
build/wf_bench --sweep report build/opt
```

**Over the 1% gate.** The [full report](opt/sweep.report) reads 64 cells plus three eight-copy retests. At p528, Lua went from 1.0107 to 1.0106 and musl from 1.0153 to 1.0107. At p1584, c-testsuite went from 1.0101 to 1.0047. The slowest placement after retesting decides each row. Neither the means nor a passing p0 clear the two misses. The [samples](opt/raw/) and [machine](opt/machine) sit beside the manifest.

The build and send used the tool from `f76995792`. The report used the reader from `fa5cb26a9`. On that later main, merging the same head gave tree `8c3471ce93dc59af88bdc6f7e34acb0f2fa4a2fd`. The only differences from the trial tree were the timing and checks guides, three benchmark tool files and gates_objcheck.c. All driver sources and the header stayed identical.
