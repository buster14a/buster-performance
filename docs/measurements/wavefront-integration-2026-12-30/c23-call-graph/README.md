# C23 call-graph repairs on 31 December 2026

The [rehearsal at 67a7fd845](https://github.com/buster14a/buster/commit/67a7fd845) adds the two source repairs to the previous C23 batch. It is not a PR branch. The [type walk](https://github.com/buster14a/buster/commit/5a372eebb) saves a changed prefix and rebuilds it in reverse. The [number parser](https://github.com/buster14a/buster/commit/450ed9b51) leaves interning to the lexer or macro reader that called it. Both individual `./build.sh check-call-graph` runs passed with the unmodified allowlist. See [#6859](call-graph-6859.txt) and [#6874](call-graph-6874.txt).

The [type isolation test](reword-test.log) exercises depth 32, 33 and 65, including the spill to a separate mapping, on both vector and v3. The [digit separator and VLA probes](cycle-smoke.log) ran on each driver in C23 and GNU23. The [aligned typedef and cast](align-probe.c) and [harness](align-check.c) ran on both drivers and Clang 23.1.4 in both modes. All six returned success. The cast attribute alone is ignored by Clang. The typedef supplies the actual 64-byte alignment. The test checks two bound evaluations and the two resulting sizes.

## Gate results

The default checks passed across staged runs on the vector host with Clang 23.1.4. No QEMU result is claimed. CHECKOUT and TMP stand for local paths. Trailing spaces are trimmed.

- The [first run](ucycles-build.log) hit limits in four self-test fixtures. Separate runs passed for the [Windows target types](retrycycles-target.log), [driver](retrycycles-driver.log), [options](retrycycles-options.log) and [values](privatecycles-values.log). An [intermediate values rerun](retrycycles-values.log) had process exits 127 while another stage was rebuilding test executables. The successful run used a separate copy of the binaries.
- The [other compiler suites](ucycles-tile.log), [optimizer](ucycles-opt.log), [C++ and calls](ucycles-cxx.log) passed.
- The [sanitizer driver](ucycles-san.log) timed out under concurrent load. Running [the driver and downstream sanitizer checks](isolated-cycles-san.log) separately passed.
