# Method

Every timed and counted run was on `benchpress`, the Ryzen 7 9700X (Linux 6.18.50-2-lts, glibc 2.44), inside
`~/buster-fast-bench/exclusive.sh`. Each input group's correctness check and timing shared one hold
(`scripts/check.sh`, called by `scripts/queue-check.sh`); the counters, phase reports and the equal-work rows took
later holds (`scripts/queue-extra.sh`, `scripts/queue-eq.sh`, `scripts/queue-eq2.sh`), and so did the reruns
listed under "Later holds". Outputs went to tmpfs (`/dev/shm`) and were deleted after each configuration's check
and after each list's timing. Within a timed list each configuration wrote its own output path, so the list's
outputs stayed on tmpfs until it ended; on the C++ `-g` input that came to about 5 GB.

## Linkers

| Linker | Version | Source |
| --- | --- | --- |
| buster `link-foreign` | main `fe606dc70c9dcefaac26b3fd87522a5acd6368c0` | `./build.sh --config Release` on benchpress (`scripts/build-tree.sh`) |
| GNU ld (bfd) | 2.47 | Arch package |
| GNU gold | 1.16 (binutils 2.47) | Arch package |
| LLD (`ld.lld`, `lld-link`) | 23.1.1 | Arch package |
| mold | 3.0.0 (`8de38c35a2df16a25f7ff87ac3ad07156a925beb`) | Arch package |
| wild | 0.10.0 | Arch package |
| bald | 1.0.1, [kevinheavey/bald](https://github.com/kevinheavey/bald) `01fbb39173b2fe3e7bf9475d434ba7322680f657` | its `scripts/build-release.sh -p bald --bin bald --no-default-features` (Rust 1.100.0 from its `rust-toolchain.toml`), debug info stripped; SHA-256 `f239ae0e95a366a77f21ae44dab6cefc11a17d577965a93d5a75c033d255cdbf` |
| RAD linker (`radlink`) | [EpicGamesExt/raddebugger](https://github.com/EpicGamesExt/raddebugger) `5b0d5f67a46af5fffa52322e95a116dabf393103` | its `./build.sh radlink release` (clang), with a `pkg-config` stub, since radlink needs no X11; SHA-256 `af3e919e6717b67d776fd9aab5d1576c1348fc60b216a281bd0687623ea35b71` |

bald and radlink were built in the cloud session and copied to benchpress, checked against `SHA256SUMS`. radlink
links only PE/COFF, so it, `lld-link` and bald's `lld-link` flavor ran on a separate PE input.

## Configurations

Each ELF linker got the clang driver's own `ld` command line (`results/setup/clang-*.txt`, from `clang -###` on
benchpress) with its output on tmpfs: `scripts/gen_lists.py` writes the lists, which are in `scripts/lists`.

- **mt** lists: each linker with its own default threads, on every CPU the harness may use. `buster` is
  `link-foreign` with its default lanes (1 + 1 per 3 MB of objects, at most 8), `buster_l8` forces 8 lanes,
  `gold_mt` is `ld.gold --threads`, `bald` is `bald --no-incremental --cache=0` (a full link), and `bald_default`
  is bald as it runs by default, which reuses an unchanged output and relinks incrementally.
- **1t** lists: one thread, the harness pinned to CPU 2 (`ld.bfd`, `ld.gold`, `ld.lld --threads=1`,
  `mold --no-threads`, `wild --no-threads`, `bald --no-incremental --cache=0 --threads=1`,
  `link-foreign --lanes 1`).
- **Equal work**: `link-foreign` leaves string merging and CIE pooling off by default, which every other linker
  does. `buster_eq` and `buster_eq_1t` add `--merge-strings --dedup-unwind`. Even so, link-foreign never merges
  `.debug_str` and `.debug_line_str`. The equal-work rows joined the lists before the groups from `synth_g` on
  ran. Groups that had already run got short `.eqmt`/`.eq1t` lists in later holds.
- **Edit loop** (`edit_*` lists): the same link, with one object (`s7.o`, `u7.o`) alternating between two
  versions that differ in one constant on every run (`{AB}` in linkbench), so an incremental linker always sees one
  changed input. `bald_incremental` is bald's default.

## Inputs

| Input | Objects | How |
| --- | --- | --- |
| `hello_pie`, `hello_static` | `hello.c` (`puts`), dynamic PIE and `-static` | `clang -O2 -c` on benchpress |
| `sqlite_o`, `sqlite_g` | SQLite 3.50.4 amalgamation's `sqlite3.c` and `shell.c`, `-O2` and `-O2 -g`, PIE, `-lm` | clang 23.1.6 in the cloud; zip SHA-256 `1d3049dd0f830a025a53105fc79fd2ab9431aea99e137809d064d8ee8356b032` |
| `synth_o`, `synth_g`, `synth_static` | 512 generated C units of 200 functions each plus `main.c` (`generators/synth.py 512 200`, the generator in buster's `docs/object-writer-and-linker.md`), `-O2` / `-O2 -g`; PIE and `-static` | clang 23.1.6 in the cloud |
| `synthcpp_o`, `synthcpp_g` | 128 generated C++ units of 40 functions each over 64 templates (`generators/synth_cpp.py 128 40 64`): standard containers, virtual classes, exceptions, so that the same COMDAT groups recur in every object; `-std=c++20 -O2` / `-O2 -g`, PIE, `clang++`'s libraries | clang 23.1.6 in the cloud |
| `buster_self` | buster's own 45 Release objects at the measured commit, linked `-static` as its build links them, minus `--wrap=__register_frame_info --wrap=__deregister_frame_info`, which link-foreign refuses (every linker links without them) | the benchpress build tree |
| `raddbg` | the RAD Debugger's `raddbg_main.c` unity unit as its `build.sh` debug build compiles it (`-O0 -g`, clang), BLAKE3's assembly in `blake3.a`, FreeType, X11, GL and EGL, PIE | `scripts/prep-rad.sh` on benchpress |
| `synth_pe_o`, `synth_pe_g` | the 512-unit C program for `x86_64-pc-windows-msvc` (`-O2` / `-O2 -g -gcodeview`), libc calls replaced by `generators/crt_stub.c`, `/ENTRY:mainCRTStartup /NODEFAULTLIB /INCREMENTAL:NO`, `/DEBUG /PDB` for the debug one | clang 23.1.6 in the cloud |

## Harness

`scripts/linkbench.c` runs every configuration of a list once per round in an order rotated each round, pinned by
its own affinity before `posix_spawn` (no `taskset` inside the timed region), with a pause before each run, after
warm-up rounds that aren't reported; a time cap ends the series. Wall time is from before `posix_spawn` to
`wait4`'s return. The user and system times and the peak RSS are wait4's: for mold, wild and bald, which fork and
return once the output is complete, they hold only the parent and are not comparable; their CPU is in the counters,
taken with `--no-fork`. Kernel CPU accounting is tick-sampled here, so sub-millisecond user and system times read 0.

Before timing, `scripts/check.sh` linked each configuration once and ran the output: the hello programs; SQLite's
shell on `select 6*7, sqlite_version();`; the generated programs (no argument, so that they take no throwing path);
buster's own output on `-E` of a two-line file. `results/check/LIST.tsv` holds each configuration's link status,
seconds, output bytes, run status and the first 16 hex digits of the SHA-256 of the run's output; every row of a
list must share that digest. RAD Debugger and PE outputs were linked but not run.

The counters (`scripts/perf-one.sh`) are `perf stat -r 5` of each one-thread configuration on CPU 2, with `taskset`
outside `perf stat`. The phase reports (`scripts/phases-one.sh`) are each linker's own: `link-foreign --time`,
`mold --perf`, `wild --time`, `bald --perf`.

## Option coverage

`scripts/probe/probe.sh` (run in the cloud, with the measured commit's `link-foreign` behind `wrapper.sh` as
clang's `--ld-path`) links one small program 47 ways through the clang driver with lld and with link-foreign and runs
both outputs; `scripts/probe/probe-distro.sh` does the same with six distributions' and build systems' default
`LDFLAGS`. Results: `results/probe/`.

## Later holds

- `scripts/queue-pe.sh`, `scripts/queue-pe2.sh`: the PE group again, after radlink failed every link of the first
  two runs (`results/first-pe-run`, `results/second-pe-run`). The lists now pass `/MACHINE:X64` and name objects
  relative to the working directory, since radlink reads an argument beginning with `/` as an option.
- `scripts/queue-thp.sh` runs `scripts/thp-probe.sh`: six rounds, the first not reported, of buster on one lane,
  buster on one lane with transparent huge pages disabled (`scripts/nothp.c` sets `PR_SET_THP_DISABLE` and execs
  the link), and bald and mold on one thread with `--no-fork`, on the 512-object and C++ `-g` inputs. Each run's
  output is deleted at once. Each row records the wall time, the system-wide `/proc/vmstat` deltas of page faults,
  THP faults and fallbacks and compaction stalls, and free memory (`results/thp`).
- `scripts/queue-one.sh` times the C++ `-g` lists again, plain and edit loop, with every configuration writing
  the same output path, so that one output at a time stays on tmpfs (`synthcpp_g.one*`, `edit_synthcpp_g.one*`).
  These lists skip GNU ld, gold, `buster_l8` and `bald_default`. Each configuration writes over the previous one's
  output.
- `scripts/queue-profile.sh` runs `scripts/profile-one.sh`. It takes a `perf record -g` (user and kernel) of buster's
  C++ `-g` link on 8 lanes and on 1 lane with no output file, and on 1 lane writing over its own previous output. It
  then times the one-lane link seven rounds in three states of the output path: absent, a 461 MB file (the other
  linkers' output size), and buster's own 777 MB output (`results/profile`).
