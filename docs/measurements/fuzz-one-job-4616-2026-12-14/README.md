# The fuzz campaigns in one drawn job (buster#4616), 2026-12-14

Evidence for [buster14a/buster#5078](https://github.com/buster14a/buster/pull/5078), which closes
[buster#4616](https://github.com/buster14a/buster/issues/4616): `BUSTER_FUZZ_ENTRY` becomes `main.c`'s definition
alone, and `drawn.yml`'s `fuzz` row runs its three campaigns in one job and one tree.

**Host.** A 4-core Intel Xeon cloud container (AVX-512 with every `host_isa.h` feature), PATH's clang 23.1.8
(`BUSTER_TOOLCHAIN=path`), lld. These are CI build-cost measurements, not compiler benchmarks: no timing here comes
from the 9700X, and the GitHub runners are faster (their full fuzz build took 645 to 870 s on merge-queue run
49279099569, against 1,436 s here).

**Settings.** `BUSTER_HOST_ARCH=vector BUSTER_SANITIZER=address BUSTER_FUZZ_AVAILABLE=1 BUSTER_LINKER=lld`, the
`build/cmake/vector-address-O3-fuzz` tree, `./build.sh --config Release`.

## main.c's cost by entry (main 94cb72d7)

In a fuzz build `main.c`'s driver unit is the complete driver, the whole compiler's text, and clang emits what its
emitted functions reach. The 4-job full build with the default entry (`main-baseline-units.tsv`; stopped while the
checker unit was still compiling, about 23 minutes in) gave `main.c` 447.1 s. `main.c`'s own command from that tree's
`compile_commands.json`, with the entry swapped, compiled in 112.7 s with `tests/fuzz/entry_override.c` and 108.3 s
with `tests/fuzz/entry_probe.c`, both at once beside the checker unit (`main-entry-compiles.txt`). The default
`src/buster/compiler/fuzz.c` calls the checker's static functions; the override calls `import_elf`, the probe nothing.

## One tree, three entries (the PR's head f9a30941)

Configuring the tree with each entry (`./build.sh configure`) and diffing `CMakeFiles/impl-Release.ninja`:
the files differ in two lines, `main.c`'s compile flags and `main.c`'s call-graph capture
(`ninja-diff-fuzz-vs-override.txt`); entry_override against entry_probe, the same two.

The new fuzz steps, run in order from `drawn.yml` itself: `steps.py` writes each step's `run:` script, with YAML
anchors resolved, and its `env:`; `run.sh` runs them as a runner's bash does (`-eo pipefail`), with `GITHUB_ENV`,
`RUNNER_TEMP` and `GITHUB_EVENT_NAME=merge_group` emulated and the item's settings from the settings step.

| Step | Status | Seconds |
| --- | ---: | ---: |
| Report sanitizer host kernel, CPU, seccomp and ptrace state | 0 | 0 |
| Set fatal sanitizer policy and verify detectors | 0 | 2 |
| Build the frontend campaign's entry and check ordinary dispatch | 0 | 1,437 |
| Fuzz the frontend with retained seeds and deterministic mutation seed | 0 | 53 |
| Build the ELF import's override's entry and check ordinary dispatch | 0 | 100 |
| Fuzz the ELF import's override with retained seeds and deterministic mutation seed | 0 | 3 |
| Build the crash-replay proof's planted entry and check ordinary dispatch | 0 | 100 |
| Prove entry override, crash preservation and exact-input replay | 0 | 1 |
| Reject every unexpected sanitizer diagnostic | 0 | 0 |

`build-*.log` are each build step's `build.sh` and Ninja lines: the frontend's 22 units in 1,435.9 s (the checker
1,432.1 s, the backend 799.6 s, `main.c` 401.5 s); each later campaign's `[2/4] Building C object ... main.c.o`, the
link and the bake, `1 units compiled`, `main.c` 96.6 s and 95.3 s, 99.7 s and 98.8 s in all. `branch-units.tsv` is the
tree's Ninja log over the three builds. The frontend ran 10,000 inputs in 53 s and the ELF override 10,000 in 2 s,
which printed `Buster fuzz entry: ELF import`; the proof left one `crash-*` input and two planted reports; the audit
found no report.

A fuzzing step whose executable fails (`BUSTER_COMPILER` a script that exits 1) exits 1 and leaves a copy of that
executable as `RUNNER_TEMP/fuzz-frontend/compiler`, for the failed run's upload.

## What a merge-queue candidate should spend

Before: 3 candidates of 9 held one campaign each, a full build each (645 to 870 s on run 49279099569), and each
uploaded build/compiler, about 115 MB, and the compile commands on every run. After: one candidate of 3 builds once
and switches twice. At the runners' speed (about 1.8 times this container's on the full build), each switch should
cost about one minute, so the job should take about 18 minutes of a runner where the three took about 45, and a passing
run uploads only the campaigns' records. The live merge-queue run is the measurement; buster#4619 records it.

## Live: buster#5078's merge-queue candidate

Run [49297474084](https://github.com/buster14a/buster/actions/runs/49297474084) (2026-12-14, passed, 26.5 minutes in
all) against the day's earlier candidate [49279099569](https://github.com/buster14a/buster/actions/runs/49279099569);
every `libFuzzer` job that ran, from the jobs API's start and end times:

| | 49279099569 (before) | 49297474084 (after) |
| --- | ---: | ---: |
| fuzz jobs run (draws, collectors, verdict) | 11 | 5 |
| their runner time | 2,975 s | 873 s |
| `libfuzzer-*` artifacts | 3: 145.5, 136.0, 135.8 MB | 1: 1.8 MB |

The campaign job, draw 1's candidate 2, took 827 s: the frontend's build 664 s and its fuzzing 24 s; the ELF
override's build 33 s and fuzzing 2 s; the crash-replay proof's build 31 s and proof 1 s. The other candidates ended
as redraws in 8 and 18 s.
