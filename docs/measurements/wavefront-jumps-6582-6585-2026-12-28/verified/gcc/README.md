# Additional execution comparison on Cloud

The GCC 13.2.0 run is a revision comparison. It is not a conformance claim.
The harness and pin come from buster f04202cb9ef6d371f54e9a7c89be0f4a80e4393d
(the first main with #6668). The drivers use the same Clang 23.1.4 vector
builds as ../final, parent 100934651f685136b7fdc3593431f3b2d56f5768
and PR 2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0. The suite stays outside both
repositories. Nothing from GCC was imported.

Follow docs/commands/gcc-torture.md at the harness revision. Run
`build/fetch-pinned gcc-torture /workspace/jumps/torture-input`, then
`build/fetch-pinned gcc-torture --verify /workspace/jumps/torture-input`.
Use the documented clang and gcc flags, 4 jobs, --timeout 8 and
--compile-timeout 30. Supply the following four drivers in order to both
`run` and `verify` with --require-pin --expect-programs 1680. Use the same
source directory for all binaries, as the path is part of the diagnostic.

```text
--driver parent-cc=main/buster-cc
--driver parent-opt=main/buster-opt --driver-arg parent-opt=-O2
--driver buster-cc=dups/buster-cc
--driver buster-opt=dups/buster-opt --driver-arg buster-opt=-O2
```

These refer to the full paths under /workspace/jumps. Results reside in
torture.tsv.xz. Unpack with `xz -dk torture.tsv.xz`. The uncompressed table
has SHA-256 d0c4ae6c8dec3a8fe4d018dc8436da5c47fd3fcb756766694ccade990d51904f.
The pinned verifier accepted all 10,080 rows. For each of cc and opt, filter
field 3 for each arm, replace that field with the same driver name and
normalize just the arm directory in the linker's original.o path. The path
differs in six link failures (medce-1 on cc and 20020720-1, 20041114-1,
compare-3, pure-1 and shiftopt-1 on opt). Compare all other bytes in
program order. Both comparisons of 1,680 rows
match, including the original and patched outcomes, first diagnostic or
failure reason, feature, and class. There are still 8 failures for cc and 15
for opt on the original suite with both revisions. The summary distinguishes
these from unsupported cases and from the reference compilers' results.
