# Placement build and local object checks

These are **local build and correctness records**. No 9700X timing was taken. The directory is named for the host on which Buster qualifies its vector build. The eight-placement, 1% time gate is still open. Local instruction counts cannot settle it.

With the verified input root in `I`, pinned toolchain on `PATH`, and paths to `wf_bench` and a new directory in `W` and `S`, the build step is

```bash
BUSTER_TOOLCHAIN=path BUSTER_SWEEP_DRIVER=buster-opt \
BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk \
"$W/wf_bench" --sweep build "$S" "$I" d65ca5dabc0ed720b0d6f598996ab4ab306fa759
```

The merge base with `origin/main` at build time was `614ae0361648b2f23b0db3a6a6ce954d65cc0d50`. [revisions.txt](revisions.txt) pins both trees and [manifest.txt](manifest.txt) records all executables. The generic filename `buster-cc` in the placement directories refers to **buster-opt**. [build.log](build.log) reports eight distinct page offsets for each of the eight checked symbols on each side.

For each arm and placement, expose its executable as `buster-opt` in its own driver directory. Run [compare.c](../compare.c) in batch mode and verify each directory with [the object manifest](../hashes/batched.sha256). [placements.tsv](placements.tsv) gives the driver and manifest digests for 16 runs, each producing 1,594 matching objects.

[identity.txt](identity.txt) compares the first placement with the independent ordinary build. Each pair has the same code section length. Seven bytes in an eleven-byte alignment gap between `frame_dummy` and `wf_cc_enter_glibc` differ. The linker split the gap at the padding symbol. [Base](base-pad.txt) and [head](head-pad.txt) disassemblies show the two encodings of no-op padding. The other bytes of each code section are equal. The local single-step counts use the exact first-placement executables.

The inputs and binaries stayed local. The project requires review of the measured source before a qualification sweep. No hardware result is inferred from the local checks.
