# Reproducing the baseline

Benchpress on 27 December 2026, Ryzen 7 9700X, Linux 6.18.50-2-lts, perf 7.2.9-1. CPU 2,
sibling 10 offline, governor performance, max sample rate 63,300/s. Each manual run gets its own
`exclusive.sh` grant with a 120 s timeout. [logs](logs/) preserves load and process snapshots inside
the grants. Other sessions' wait messages and raw sample addresses are omitted.

The following commands assume a private work directory with this record's `scripts/` and
a clean buster checkout at `base/`. Use the project's pinned Clang 23.1.4 and
`BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags` with the per-program flags in
`src/buster/app/drivers.flags`. The stock drivers were built on benchpress and the diagnostic
drivers cross-built with the same Clang revision and target flags. See
[base-build.log](logs/base-build.log) and [diagnostics.sha256](logs/diagnostics.sha256).
The system linker, libc and paths in debug info can change absolute PCs. Recheck the PC ranges
of `sites.c` for a different binary.

Prepare on the build machine, using the same inputs for both builds.

```sh
base=44984253b78fc8c52df1d770e010955903999858
test "$(git -C base rev-parse HEAD)" = "$base"
cc -O2 base/src/buster/tools/ci/fetch-pinned.c -o fetch-pinned
./fetch-pinned wavefront "$PWD/wavefront-inputs"
mkdir -p wavefront-inputs/raddebugger/build
git -C base worktree add --detach ../probe "$base"
git -C probe apply ../scripts/probe.patch
cp scripts/elf_probe.h probe/src/buster/compiler/
scripts/build-drivers probe probe-bin buster-cc buster-wf
PROBE_FLAGS=-DIBS scripts/build-drivers probe ibs-map-bin buster-cc
for t in read sites share; do cc -O2 -Wall -Wextra -Werror "scripts/$t.c" -o "scripts/$t"; done
```

Transfer `wavefront-inputs/` without .git directories, the scripts, the diagnostic drivers and
`scripts/read`. Set the lock owner and title in `scripts/locked` for the session doing the replay.
Run from the private work directory on benchpress.

```sh
mkdir -p logs
scripts/locked scripts/build-drivers base base-bin buster-cc buster-wf wf_bench wf_gates >logs/base-build.log 2>&1 && echo 0 >logs/base-build.exit
scripts/sequence scripts/baseline.plan
scripts/sequence scripts/profile.plan
scripts/sequence scripts/extra.plan
```

Collect the results, then on the build machine run

```sh
scripts/sites stock/*.pcs >stock/sites.tsv
scripts/share profile/*.tsv >shares.tsv
```

## What the probes measure

* The stock record uses cold processes for `perf stat` and `perf record`, the trace driver for warm
  `--perf-stages` and `readelf -SW` on the production objects. See [stock](scripts/stock),
  [record](scripts/record), [inputs](scripts/inputs) and the [pinned corpus check](logs/stock.log).
* [probe.patch](scripts/probe.patch) inserts boundaries only in a detached tree. In the trace build
  those switch the existing stage counter. In the production-shaped build [elf_probe.h](scripts/elf_probe.h)
  reads a fresh group of four per-process user events (cycles, instructions, L1D load misses and
  `0x100001ea0`, BE_STAL) before each phase. Times are the perf group's enabled time, which also
  covers time in kernel calls, and TSC ticks. [read.c](scripts/read.c) rejects a phase below
  99.5% running time. No correction for probes is subtracted. The empty interval gives the scale of
  overhead, e.g. 93 user cycles on raddbg. Treat near-empty phases as overhead.
* `prep` includes alias, weak and alignment work. `null`, `fold`, `got`, `tls` and `unnamed`
  are individual steps before layout. `eh_measure` and `eh_write` cover unwind metadata and its
  own relocations. `sections` includes the alignment gaps. `sym_str` includes checking space for
  the remaining headers. `tail` includes section headers and finalizing the mapped file length.
  `file` is the separate `wf_write_elf_file` call. The name census in between is untimed and
  can change cache state for `file`. The end-to-end comparisons use uninstrumented executables.
* `pack` sums `sym_str` and the three `rela_` rows in each compile. `symbol_and_reloc`
  includes `null` through `unnamed` as well. [share.c](scripts/share.c) also reports `pack` plus
  `fold` alone. The values in `*.medians` are medians of the corresponding per-compile totals.
* In the IBS build the boundaries record CLOCK_MONOTONIC instead of opening events. [ibs](scripts/ibs)
  collects `ibs_op` with data addresses and the same clock, without disabling ASLR. [read.c](scripts/read.c)
  matches user-space samples from the non-PIE compiler by PID and nanosecond interval, including time
  in callees. It classifies addresses against that exact process's input allocations and the section
  ranges of its actual object. These samples exclude the census and file handoff. No process's maps
  or full perf.data files are needed after aggregation. `weight` sums perf's load weights and `gt80`
  counts weights over 80. The observations are sparse and overlap in time. No conversion of summed
  weights to elapsed cycles or of store samples to cache misses is justified.
