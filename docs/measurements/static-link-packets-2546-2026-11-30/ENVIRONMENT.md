# Environment, provenance, and reproduction

This record covers local diagnostic work for [buster issue #2546](https://github.com/buster14a/buster/issues/2546) on 2026-11-30. It is not a 9700X qualification. The raw machine/toolchain capture is [environment.txt](environment.txt); full SHA-256 values for sources, input object, measured executables, generated outputs and runtime inputs are in [input-binary-source-sha256.txt](input-binary-source-sha256.txt). Compiled executables, runtime archives, snapshots, and object files are intentionally not included in this record.

## Source identity

| Label | Source |
| --- | --- |
| `base` | `cde94d260a91220001ff5bc1470f1a5f4feee0eb` |
| `head` (published; use for reproduction) | [cfedede555033152bedbaf7e62d8bd5f1b052997](https://github.com/buster14a/buster/commit/cfedede555033152bedbaf7e62d8bd5f1b052997) |
| Tested local implementation commit | `f6648e5918e0b40e1487186b2a4409956be2c649` |
| Identical local/published tree | `a5f0ed8601eac4854b6d21f14cbfb6afadcedcdc` |
| Rebase parent | `ad73e18c53513da29734c00ed8df501f3db2d631` |
| `prefault` | Isolated export of `f6648e5918` plus [staging-prefault.patch](staging-prefault.patch); rejected experiment |

The head measurement executable was compiled before the final rebase. The intervening parent change affected unrelated checker code: `git diff cde94d260 ad73e18c5 --` the measured runtime, snapshot, binding, executable and lane source files is empty. The compiled packet source is the final implementation, not a later variant. The measured executable hashes also identify the exact programs used.

The local implementation commit is recorded as build provenance. Publication through GitHub's Git Data API gave the same source tree the published commit identity above. Exact tree equality preserves the measured implementation despite the different commit object. Both local and published DCO audits are retained under `tests/release/`; the published commit was also read back by the publishing session. Reproduce from reachable commit `cfedede555033152bedbaf7e62d8bd5f1b052997`, not the local-only commit object.

| Artifact | SHA-256 |
| --- | --- |
| `fresh_link.c` | `0b2e3cde916e11bcee98534cd4ceb24e092695dad73df5610728d86d4f763093` |
| `hello.o` | `f28244471614f77dd5a581f362d984c6a9fe9c973e4471a3684010696a80977d` |
| `fresh-link-base` | `9361497cee988377d25a7b3616b6d8071e1476dc2b590202f0e3b36c3cb53833` |
| `fresh-link-head` | `79dbf1f9b26caa38205575a6e4ce38930add1d4c2f53585148a8180acb2e86ce` |
| `fresh-link-prefault` | `f4fc249664a50bd27ac6c167579b15e0911909278ce24ad2f9d5dcdda1a001ce` |
| `summarize.c` | `d724b54c28220170392a63fb51f664e2a283e3d9795a5618f9dc8ab53f04f131` |

The host reports AMD EPYC 9V74, Zen 4, with nine permitted logical CPUs, Linux 6.18.57, Debian 13, glibc 2.41, GCC 14.2.0 and Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). CMake is 4.4.3 and Ninja 1.13.2. The CPU exposes the vector build's required AVX-512, VAES and GFNI features. `lscpu` cannot inspect the missing sysfs CPU topology, so the raw capture includes `/proc/cpuinfo` and affinity instead. The output filesystem is reported by `stat -f` as `ext2/ext3`, with 4096-byte blocks; this label is preserved without inferring a more specific backing arrangement.

Timing invocations used CPU 0, one lane and one process at a time, `BUSTER_HUGE_PAGES=0`, and pre-existing regular output files. No system page-cache eviction, frequency control or hardware-counter capture was performed. The machine is virtualized and shared; balanced ordering reduces drift but does not make it an isolated performance host.

## Fresh-process diagnostic build

The commands below retain the original absolute paths. For another checkout, replace the common workspace prefix and toolchain paths consistently. The original source files needed are included in this directory; clone the compiler at the revisions above. Copy `fresh_link.c` and `hello.c` into the measurement working directory.

For fresh source checkouts at those paths:

```bash
git clone https://github.com/buster14a/buster.git /workspace/scratch/99a551fac3d0/buster
git -C /workspace/scratch/99a551fac3d0/buster checkout --detach cfedede555033152bedbaf7e62d8bd5f1b052997
git -C /workspace/scratch/99a551fac3d0/buster worktree add --detach \
    /workspace/scratch/99a551fac3d0/buster-base cde94d260a91220001ff5bc1470f1a5f4feee0eb
```

```bash
source /workspace/scratch/99a551fac3d0/toolchain/env.sh
measure_dir=/workspace/scratch/99a551fac3d0/link-measure
/usr/bin/gcc -O0 -fno-builtin -fPIE -c "$measure_dir/hello.c" -o "$measure_dir/hello.o"
nm -u "$measure_dir/hello.o"

for version in base head; do
    checkout=/workspace/scratch/99a551fac3d0/buster
    if [ "$version" = base ]; then
        checkout=/workspace/scratch/99a551fac3d0/buster-base
    fi
    clang -O3 -march=x86-64-v4 -maes -mgfni -mvaes \
        -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni \
        -I"$checkout/src" -fwrapv -funsigned-char -fno-strict-aliasing \
        -Wall -Werror -Wno-unused-function -fno-stack-protector \
        -DBUSTER_HOST_STATIC=1 -ffunction-sections "$measure_dir/fresh_link.c" \
        -static -pthread -fuse-ld=lld -Wl,--gc-sections -lm \
        -o "$measure_dir/fresh-link-$version"
done
```

`nm` reports only `printf` undefined. These are ordinary vector Release kernel flags, with the link modules included in one translation unit. This is a standalone diagnostic executable, not the complete compiler driver or its startup registration. No Release-parts build was used for timing.

The prototype build used the same command with the include root replaced by `link-measure/prefault-source/src` and the output name `fresh-link-prefault`. That isolated source was originally exported from the tested local commit, then the retained patch applied. Reproduce the identical overlay with `git archive cfedede555033152bedbaf7e62d8bd5f1b052997 -- src`, extracted into `prefault-source`, and apply `staging-prefault.patch` there. The overlay itself is not retained here because the published revision and patch reproduce it.

## Snapshot priming and output preparation

Each binary was primed in separate processes, with a different cache directory per executable. All three kinds were primed for each measured binary. Recompiling a harness changes snapshot identity and requires priming again. The existing output files were created by separate smoke invocations and kept between measured invocations; retained campaign rows all have `write_mode=1`.

```bash
export BUSTER_HUGE_PAGES=0
measure_dir=/workspace/scratch/99a551fac3d0/link-measure
for version in base head prefault; do
    for kind in static dynamic static-pie; do
        "$measure_dir/fresh-link-$version" \
            --cache "$measure_dir/cache-$version" --kind "$kind" --prime
        "$measure_dir/fresh-link-$version" \
            --cache "$measure_dir/cache-$version" --kind "$kind" \
            --object "$measure_dir/hello.o" --output "$measure_dir/hello-$kind-$version" \
            --cpu 0 --runs 3
    done
done
```

The original smoke outputs and priming receipts are under [smoke](smoke/). They are correctness/setup evidence, not included in either campaign summary. The exact priming invocation predates the campaign's explicit `BUSTER_HUGE_PAGES=0`; priming time is excluded and the campaign's page policy is explicit.

## Campaign 1: baseline and packets

The run order and arguments were:

```bash
export BUSTER_HUGE_PAGES=0
measure_dir=/workspace/scratch/99a551fac3d0/link-measure
mkdir -p "$measure_dir/campaign-packets"
for round in {1..80}; do
    if ((round % 2)); then versions='base head'; else versions='head base'; fi
    for kind in static dynamic static-pie; do
        for version in $versions; do
            "$measure_dir/fresh-link-$version" \
                --cache "$measure_dir/cache-$version" --kind "$kind" \
                --object "$measure_dir/hello.o" --output "$measure_dir/hello-$kind-$version" \
                --cpu 0 --runs 10 \
                > "$measure_dir/campaign-packets/$kind-$version-$round.tsv"
        done
    done
done
```

The 480 invocations contain 4,800 raw rows. For each kind/version, there are 80 fresh rows (iteration 0), 640 warm rows (iterations 2 through 9), and 80 retained transition rows (iteration 1) omitted from the fresh/warm summaries by rule.

## Campaign 2: baseline, packets, and rejected population prototype

```bash
export BUSTER_HUGE_PAGES=0
measure_dir=/workspace/scratch/99a551fac3d0/link-measure
mkdir -p "$measure_dir/campaign-prefault"
for round in {1..48}; do
    case $((round % 6)) in
        0) versions='base head prefault' ;;
        1) versions='head prefault base' ;;
        2) versions='prefault base head' ;;
        3) versions='prefault head base' ;;
        4) versions='head base prefault' ;;
        5) versions='base prefault head' ;;
    esac
    for kind in static dynamic static-pie; do
        for version in $versions; do
            "$measure_dir/fresh-link-$version" \
                --cache "$measure_dir/cache-$version" --kind "$kind" \
                --object "$measure_dir/hello.o" --output "$measure_dir/hello-$kind-$version" \
                --cpu 0 --runs 10 \
                > "$measure_dir/campaign-prefault/$kind-$version-$round.tsv"
        done
    done
done
```

The 432 invocations contain 4,320 raw rows. Each kind/version has 48 fresh, 384 warm, and 48 retained transition rows. All six version permutations occur equally often. No retained sample was removed for elapsed time or page faults.

## Summary reproduction

The raw files are stored in [campaigns.tar.gz](campaigns.tar.gz), with exactly 912 TSV members: 480 in `campaign-packets/` and 432 in `campaign-prefault/`. [campaigns-members.txt](campaigns-members.txt) records every member. The archive passed gzip integrity checking and a content comparison against the original directories before only the evidence-copy directories were removed. The original workspace raw files were kept. The archive SHA-256 is `cfbeaa61b4095b7f7abe3ef841a31f80a2ff4fcfdc5f241fee6c7f0162608d5f`.

The retained summarizer checks headers and integer fields, stage sums, sequential run numbering, CPU and work invariants, constant build IDs, and in-place write mode across every row, including excluded iteration 1. Medians use the midpoint of the two central values for even sample counts; p90 uses nearest rank. Total-stage medians are computed from each row's total, not by adding medians of separate stages.

```bash
sha256sum -c campaigns-sha256.txt
tar -xzf campaigns.tar.gz
cc -std=c17 -O2 -Wall -Wextra -Werror summarize.c -o summarize
./summarize campaign-packets/*.tsv > campaign-packets-summary.tsv
./summarize campaign-prefault/*.tsv > campaign-prefault-summary.tsv
```

[summarizer-checks](summarizer-checks/) preserves a known-value synthetic dataset and rejection witnesses for inconsistent work and non-in-place writes. The synthetic rows are separate from the real campaign directories.

## Existing Release unit tests and broader workload

[tests/release/build-link-harness.sh](tests/release/build-link-harness.sh) is the original exact build recipe. It builds the existing `main_unit_link`, `main_unit_executable`, `main_unit_dynamic`, `snapshot_benchmark`, `bind_benchmark`, and `link_benchmark` CMake targets with ordinary Release flags and one build job, then links them with the retained [dispatcher](tests/release/link-harness.c). The same dispatcher source was used for base and head. For reproduction, place it at `buster-base/build/link-harness.c` before invoking the script; its original absolute-path environment setup is preserved as [env.sh](tests/release/env.sh).

The relevant commands run from their source checkout were `build/link-harness test-link`, `test-snapshot`, `test-executable`, `test-static --cross-check`, `test-dynamic --cross-check`, and `test-bind --cross-check`; the head also ran plain `test-bind` and `test-snapshot --seed 19`. The logs distinguish the standalone dispatcher's unsupported compiler-invocation fixtures from tests that passed.

The broader workload used the unchanged existing benchmark driver. Four completed commands ran sequentially, with base/head order in round 1 and head/base in round 2:

```bash
source /workspace/scratch/99a551fac3d0/toolchain/env.sh
export BUSTER_HUGE_PAGES=0
measure_dir=/workspace/scratch/99a551fac3d0/link-measure
for round in 1 2; do
    if [ "$round" = 1 ]; then versions='base head'; else versions='head base'; fi
    for version in $versions; do
        checkout=/workspace/scratch/99a551fac3d0/buster
        if [ "$version" = base ]; then checkout=/workspace/scratch/99a551fac3d0/buster-base; fi
        "$checkout/build/link-harness" benchmark-link \
            --functions 1,2000,102400 --filler 8 --runs 11 --cpus 0 --only direct \
            --kinds dynamic,static,static-pie --directory "$measure_dir" \
            --cache "$measure_dir/benchmark-cache-$version" \
            > "$measure_dir/benchmark-link-$version-$round.log" 2>&1
    done
done
```

These commands include the benchmark's generated-program execution/checks and state restoration. Snapshot construction, when reported as `written` in their headers, occurs before the benchmark's reported direct-path intervals. The raw logs are under [benchmark-link](benchmark-link/).

The slower large static-PIE totals in the first two broad runs led to six targeted balanced pairs, all retained. Their command was the same, with rounds `1..6`, odd rounds `base head`, even rounds `head base`, `--functions 102400`, `--runs 21`, and `--kinds static-pie`. The log name was `benchmark-large-pie-$version-$round.log`. This follow-up did not reproduce the original head slowdown; the order-sensitive spread and limits are discussed in the main README.

## Sanitizers and direct advice probe

[tests/sanitizer/build.sh](tests/sanitizer/build.sh) preserves the exact one-job `-O1` ASan/UBSan/bounds build of the three owning unity units and its dispatcher. [run-tests.sh](tests/sanitizer/run-tests.sh) preserves successful snapshot/binding commands and options. Leak detection was disabled after the separately retained LSan-enabled attempt failed because the environment disallowed its required tracing facilities; the original failure logs and statuses remain alongside the successful rerun. No system security setting was changed.

The capability and fallback sources are ordinary C:

```bash
/usr/bin/gcc -O2 -Wall -Werror populate_probe.c -o populate-probe
/usr/bin/gcc -O2 -Wall -Werror deny_populate.c -o deny-populate
./populate-probe > populate-probe-supported.txt
./populate-probe --skip-advice > populate-probe-control.txt
./deny-populate ./populate-probe > populate-probe-forced-fallback.txt
```

The complete staging experiment, correct output witnesses and final rejection decision are in [PREFAULT.md](PREFAULT.md) and the main README. The source overlay, cache contents, generated ELF files and sanitizer binaries are not needed to reproduce the record and are not included.
