# The RAD Debugger in CI: clang against the tape path (buster#3880)

The owner asked on 2026-12-01 that CI compile and test the RAD Debugger the way it does SQLite (buster#146): its
programs built by clang and by buster, the same inputs run through each build, every buster build's outputs and exit
statuses byte for byte clang's. This is the evidence for buster#3880's harness, `test-raddebugger`
(`src/buster/compiler/raddebugger_test.c`), and its correctness row. The design summary is buster's
`docs/commands/c-testsuite.md`, "The RAD Debugger's programs (#3880)". The manual check it automates is
[tape-raddebugger-3743-2026-11-30](../tape-raddebugger-3743-2026-11-30).

## Inputs and machine

- [EpicGamesExt/raddebugger `5b0d5f67a46af5fffa52322e95a116dabf393103`](https://github.com/EpicGamesExt/raddebugger/tree/5b0d5f67a46af5fffa52322e95a116dabf393103)
  by buster's `tools/ci/fetch-raddebugger.sh` (MIT; its generated sources are checked in).
- buster `b294a5db` (the harness, on `main` `51254575`), and for the runs that need the tape path to keep RAD's units,
  the same commit merged with buster#3883's head `48cf9972` (on `main` `7edaaff1`), the fix of the `-w` regression the
  RAD session reported on buster#3820 on 2026-12-01. Release, built with CI's LLVM 23.1.4, `-march=native`.
- A Claude Code cloud container: 4 CPUs of an Intel Xeon @ 2.30 GHz with AVX-512, 15 GB, Ubuntu 24.04.5, its
  clang 23.1.6 as the reference and linker, and RAD's build packages from Ubuntu 24.04 (`libx11-dev`
  2:1.8.7-1ubuntu0.1, `libxext-dev` 2:1.3.4-1build2, `libxfixes-dev` 1:6.0.0-2build1, `libxrandr-dev`
  2:1.5.2-2build1, `libgl-dev` and `libegl-dev` 1.7.0-1build1, `libfreetype-dev` 2.13.2+dfsg-1ubuntu0.2,
  `pkg-config` 1.8.1-2build1). The hosted rows pin Ubuntu 26.04's (`tools/ci/raddebugger-packages.sh`).

## What the full pipeline and the tape path do with the units on `main` (`logs/probe-on-main.txt`)

On `main` `51254575` every build of every unit exits 1 with `-c`, `-g` and `-w`:

- **The full pipeline (Tier 0, `--tier1`)** has never compiled them: AVX-512 intrinsics ("vector machine operation
  unavailable at this target", `metagen`, `radbin`), 16-byte atomics (`lnk.c`) and a declaration in a statement
  expression (`linux_demon.c`'s `LNX_RETRY_ON_EINTR`, `raddbg_server`, `raddbg`). Only the tape path does (buster#3743).
  The owner chose to run clang against the tape path; the harness's `--builds` takes `tier0` and `tier1` for when they
  can (`logs/all-builds-with-3883.txt`: Tier 0's build fails at those errors, and the command stops there).
- **The tape path** left all five on `main` at buster#3820's checks (a vector's two typedefs, and warnings `-w` turns
  off); the full pipeline behind it then fails. buster#3883 fixes that.

## The row (`logs/row-with-3883.txt`)

`tools/ci/correctness.tests`' "Test the RAD Debugger's programs by the tape path against clang's", run through
`build/compiler parallel --jobs 4` with buster#3883 merged: **passed in 12.3 s, 18.6 s of CPU, 604 MiB peak**. It holds
the stand-in case (about 1.5 s) and the real tree: five units the tape path's (`.comment` "buster tape"), and all
eight runs clang's: `metagen`'s 50 generated files, `radbin --rdi` of clang's `radbin`, `raddbg_server` and `raddbg`,
`radbin --breakpad raddbg_server`, `raddbg --bin --rdi raddbg_server`, `radlink /BREPRO` of the harness's seven-object
Windows program (its PE, PDB and RDI) and `radbin --rdi` of its PDB. In the first runs, clang's five `-O0 -g`
compiles took 11.6 s one after another (7.1 s of it `raddbg_main.c`); the harness runs a build's five at once. The tape
path's took 0.5 s; each build's runs about 2 s. clang's own outputs were the same over three runs of the converters on
`raddbg` (`--rdi`, `--bin --rdi`, `--breakpad`).

What the first runs found about the programs, which the harness now does:

- `metagen` prints its absolute search path, and `radlink` its working directory: every build's run of a command is
  in the same directory (`DIR/run`).
- `metagen` finds `../src` from its own executable's directory, not its working one: each build's `metagen` is copied
  into the run's `build/` directory, as `build.sh` runs it from there, and removed before the comparison.
- `radlink` reads an argument that starts with `/` as an option: the objects are named from the run's directory.

## On hosted runners

buster#3885's first head (`d37058ab`, with buster#3883 merged) ran the whole hosted contract, and it passed:

- **The vector row** ([run 46652361615](https://github.com/buster14a/buster/actions/runs/46652361615), job
  142660683006, `logs/hosted-row-46652361615.txt`): on an Intel Xeon 6973P-C, the heading **passed in 7.6 s, 12.4 s
  of CPU, 585 MiB peak**, five units the tape path's and eight runs clang's. Every pinned package was the version
  `tools/ci/raddebugger-packages.sh` names. The 6973P-C is among the fastest CPUs hosted runners draw: on
  2026-11-11 it took 0.64 of the EPYC 7763's time, so the slowest would take about 12 s.
- **The inputs drill** ([run 46652362312](https://github.com/buster14a/buster/actions/runs/46652362312),
  `logs/hosted-inputs-drill-46652362312.txt`): a cold preparation acquired RAD's mirror from the network, a warm one
  read it from its cache, and a shard whose every source was down checked the tree out of the handoff and found the
  pinned packages installed from the bundle alone.

## radlink's race, which the merge queue found (`logs/radlink-race/`)

buster#3885's first merge-queue candidate ([run 46656805170](https://github.com/buster14a/buster/actions/runs/46656805170),
item a1, the vector ASan row; `queue-candidate-46656805170-a1.txt`) failed the heading: `radlink`'s PDB, linked by the
tape build, differed from clang's build's. The PR's plain rows had passed twice, and twelve idle links locally had all
been the same bytes. Neither build decides it:

- **It is `radlink`'s own.** Its threads write the PE and the PDB and print their "File ... written" lines in the
  order they finish, and the PDB numbers two modules' streams in that order: the two PDBs differ in two swapped 16-bit
  values (245 and 489). Under four busy loops on a 4-CPU container (`stress.sh`, `stress-output.txt`), the printed order
  changed in 12 of 20 links of one build, and in 5 of 20 with `/RAD_WORKERS:1`; `radbin --rdi` was stable in 6 of 6.
  The ASan compiler (with CI's `ASAN_OPTIONS`) reproduced the PDB's swap in one run of three (`asan-reproduction.txt`);
  its `lnk.c` object is the Release compiler's, byte for byte.
- **What stays the same:** the PE and `radlink`'s own RDI, and clang's `radbin --rdi` of either PDB.
- **The fix** (buster `146bf06ef`, in buster#3885): a run may compare its printed lines sorted, and name a file to
  compare as the reference build's `radbin --rdi` of it, made in the run's directory after each build's link (`diff -r`
  skips the file itself). `radlink`'s run does both; its PE and RDI are still compared byte for byte. With it, six
  loaded runs by the Release compiler and six by the ASan one passed (`after-the-fix.txt`). Planted in the tape build's
  link: a changed line, a changed PE, a truncated PDB and four bytes overwritten at 50,000 and at 100,000 each fail
  the run; four bytes at 150,000 or 190,000, and the free-page map at 8,192, don't: the conversion doesn't read them.
  That is what the canonical view gives up.

## Merged

buster#3885 merged on 2026-12-01 at 16:04 UTC (`60b7a348d`), after #3883 (the tape path's `-w` fix). Its merged queue
candidate ([run 46680044142](https://github.com/buster14a/buster/actions/runs/46680044142),
`logs/queue-run-46680044142.txt`) ran the heading in every configuration with the fixed comparison: address 10.8 s
(the item whose first candidate failed on `radlink`'s race), memory 8.5 s, thread 9.5 s, plain 9.4 s and 9.8 s, on
EPYC 9V74, 9V45 and Xeon 6973P-C runners, every item's peak 585 MiB.

## The harness's own cases

- **The stand-in** (`logs/left-stand-in.txt`): a tree of five one-line programs whose `lnk.c` has a case range, which
  clang and the path's fallback compile and the tape path leaves. The command fails at the tape path's build, on
  `--tape's lnk.c: the tape path left it (FAILED: a case range; the compile exited 0)`, with clang's build built and no
  run started; the row asserts each of those.
- **Planted faults in the comparison** (the harness with a temporary hook, built with this session's own local
  equivalent of buster#3883's fix, which it withdrew for buster#3883): after each tape run, an output file changed
  (`logs/fault-file.txt`), the printed output changed (`fault-output.txt`), the exit status changed
  (`fault-status.txt`), and a file added (`fault-extra.txt`). Each fails all seven runs it reaches (the PDB's needs the
  link's, which failed) with a `DIFFERS` line naming what differs.
- **A planted fault in the tape check** (`logs/fault-tape-check-row.txt`): the unit's line still printed but its
  effect removed (`unit_ok = true`). The row fails: the stand-in no longer stops at `--tape's programs: FAILED`.
- `tests/ci/caches.sh` (a hit, a miss, a corrupted mirror and a tree without a unit), `tests/ci/hosted-offline.sh`
  (the mirror acquired, cached, read offline, missing) and `tests/ci/feedback.sh` pass; `costs --self-test` and
  `changes --self-test` pass after `costs refresh`; `check-call-graph` finds no cycle.

## Limitations

- The local timings are a cloud container's; the hosted one is one runner's, one run. None is the 9700X's, which
  lacked RAD's libraries on 2026-12-01 (its heading skips until they are installed).
- `raddbg`'s window under Xvfb, which the manual check compared, is left out: it needs Xvfb, ImageMagick and an 8 s
  wait, for a comparison the converters' runs already make of the same program's code.
