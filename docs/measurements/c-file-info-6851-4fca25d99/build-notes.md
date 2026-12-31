# Build and placement checks

The same wf_bench executable from f76995792 handled every comparison. The builds used the driver flags of the revision being built, the znver5 host flags, and the eight standard pads. For each timed pair, host, toolchain, linker and inputs were the same for the base and head. Only the programs that passed the original driver and placement checks went on to timing.

| Driver | Build environment | Result before timing |
| --- | --- | --- |
| buster-cc | Debian, LLVM 23.1.4, GNU ld 2.44 | Eight distinct page offsets for all seven symbols on both sides |
| buster-cxx | Debian, LLVM 23.1.4, GNU ld 2.44 | Three base symbols shared offsets at p0 and p1584 |
| buster-cxx | Benchpress, LLVM 23.1.4, GNU ld 2.47 | Eight distinct page offsets for all seven symbols on both sides |
| buster-opt | Debian, LLVM 23.1.4, GNU ld 2.44, LLD 23.1.4 or mold 3.0.0 | At p0 and p1584, wf_sink_walk_expr, wf_sink_walk_body and wf_opt_ssa_finalize each had the same offset on the head |
| buster-opt | Benchpress, LLVM 23.1.4, GNU ld 2.47 | The three collisions above and two more at p0 and p3696 on the head |
| buster-opt | Benchpress, system Clang 23.1.1 | The copied base p0 driver failed the mode check before placement verification |
| buster-opt | Debian, Clang 22.1.8, GNU ld 2.44 | Eight distinct page offsets for all ten symbols on both sides |

## Reproduction

Use a checkout at 4fca25d99 with origin/main pointing at fa5cb26a9. Build wf_bench from f76995792 as described in docs/commands/wavefront-timing.md and fetch the pinned Wavefront inputs. The defaults stage LLVM 23.1.4. To use the compiler on PATH, set BUSTER_TOOLCHAIN=path for the build command. Use the same compiler for both arms. Every command on Benchpress that builds or tests uses exclusive.sh. The sweep controller acquires its own holds.

    export BUSTER_SWEEP_DRIVER=buster-cc
    export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220
    wf_bench --sweep build "$DIR" "$INPUTS" 4fca25d990b1917047751cd6ca9afb496d800f44
    wf_bench --sweep send "$DIR" "$OWNER" "$TITLE" https://github.com/buster14a/buster/pull/6851
    wf_bench --sweep report "$DIR"

For buster-opt, change BUSTER_SWEEP_DRIVER to buster-opt. For buster-cxx, use buster-cxx and set BUSTER_SWEEP_CORPORA to headers.
