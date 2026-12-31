# File context and diagnostic spans in the C preprocessor

[PR 6851](https://github.com/buster14a/buster/pull/6851) compares [7019cea4a](https://github.com/buster14a/buster/commit/7019cea4ad9ec2530772c589760009d2414c7ad3) with its merge base [4f29bf643](https://github.com/buster14a/buster/commit/4f29bf643eeebc51adc2d70a4bc47e178dc28c4c). The merge keeps the diagnostic classification recorded on header entry until a GNU line marker changes it. The new fixture checks that a nested header inherits that change even when its parent was found in a system directory.

## Checks

All 16 local Wavefront gates passed across two invocations with Clang 23.1.4 and QEMU 10.0.13. Both used the same commit, vector target and inputs fetched by fetch-pinned wavefront. The [first run](gates-first.txt) lacked EGL headers in the local development packages. After staging libegl-dev and the library search path, the [second run](gates-after-egl.txt) covered both affected gates and the gates that had yet to run. The commands below use INPUTS for the pinned directory.

    wf_gates --require-qemu --arch vector --inputs "$INPUTS"
    wf_gates --require-qemu --arch vector --inputs "$INPUTS" --only build,tile,rad,objcheck,opt,san,cxx,calls

The [driver](driver.txt) and [value](values.txt) suites had zero failures. The [base-area module check](base-area.txt) passed. The unrestricted module check reports the same nine findings at [the base](modules-base.txt) and [the head](modules-head.txt). Neither reports the lazy accessor from #6818.

## 9700X comparisons

The path check counted 819 changed lines in driver sources including the preprocessor. Both C drivers use the five-corpus text profile. The C++ driver uses its full headers profile. The PR changes neither the build rules nor the file structure. The comparison tool, placement checks and fetch-pinned inputs are from the head. Clang 23.1.4 compiled each revision with its own driver and host flags. All timing runs used the shared lock on Benchpress.

[Generated objects](same-objects.txt) match in all 74 comparisons. The two p0 buster-opt builds compiled speedtest1.c and sqlite3.c, all 34 Lua sources, and radbin at -O2 with and without --wf-opt. Each pair exited successfully and matched byte for byte. The two driver hashes at the top of the log are the prefixes of the p0 hashes in the [optimizer manifest](opt/manifest).

The comparison used [samerun.sh](https://github.com/buster14a/buster-performance/blob/1dcd4c621c049d28a9fc24dcae2cd752b36074e8/docs/measurements/wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh), pointing the FreeType include at the locally staged package. Inputs were the pinned Wavefront bundle and SQLite 3.53.2's test/speedtest1.c with SHA-256 b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675.

Each driver directory contains the placement output, manifest, machine name, raw samples with receipts and unedited report. Use the following commands at the head with origin/main containing the base. For buster-opt, set BUSTER_SWEEP_DRIVER to buster-opt. For buster-cxx set that variable to buster-cxx and BUSTER_SWEEP_CORPORA to headers. Use a fresh directory for each build.

    clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
    export BUSTER_SWEEP_DRIVER=buster-cc
    export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220
    build/wf_bench --sweep build "$DIR" "$INPUTS" 7019cea4ad9ec2530772c589760009d2414c7ad3
    build/wf_bench --sweep send "$DIR" "$OWNER" "$TITLE" https://github.com/buster14a/buster/pull/6851
    build/wf_bench --sweep report "$DIR"

All 88 cells passed on the first attempt. The largest elapsed-time ratios were 1.0065 for [buster-cc](cc/sweep.report), 1.0075 for [buster-opt](opt/sweep.report) and 1.0063 for [buster-cxx](cxx/sweep.report). Each report gives the ratios by placement alongside the controls.
