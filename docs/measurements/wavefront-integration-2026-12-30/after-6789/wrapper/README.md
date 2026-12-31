# Reusing a wrapper with an outer alternative

The [review example](https://github.com/buster14a/buster/pull/6762#issuecomment-8244490192) reproduces on 2ef987a1a. Four conditional declarations make the header large enough for the wrapper index. The first input defines OUTER and WARM_0. The second defines OUTER as zero, leaving all four inner guards inactive. The outer alternative still needs its name and trailing tokens checked.

[Before](tail-before.log) and [after](tail-after.log) use ordinary builds of both drivers. Exit 0 is acceptance. All four warm batch failures in each driver went from undiagnosed to the same diagnostic as a cold input. The skipped control remains accepted. The [fixture that fails](warm-fixture-before.log) on the original code [passes](warm-fixture-after.log) with [d8f6c7ae6](https://github.com/buster14a/buster/commit/d8f6c7ae6f9a79d061377820745b4b3129ef9788).

For the [before trace](trace-before.log) and [after trace](trace-after.log), [tracetail.py](tracetail.py) writes a private copy of pp.c in build/trace/buster/compiler. Add `-Ibuild/trace` before `-Isrc` in a separate build of buster-cc. The trace writes only to stderr. The original reports `index-build indexed` for the batch. The fixed version attempts the build and declines that shape. The production compiler contains no tracing changes.

To reproduce, set WORK to a directory with the two regular drivers and the separate traced-cc binary. Create an empty warp-vfs subdirectory there and run `bash batchtails.sh buster-cc buster-opt traced-cc`. The [script](batchtails.sh) emits each input sequence followed by the exit status and diagnostics.
