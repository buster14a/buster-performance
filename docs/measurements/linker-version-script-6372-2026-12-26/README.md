# Matching version scripts in Buster [#6372](https://github.com/buster14a/buster/issues/6372)

Measured on 26 December 2026 on benchpress, a Ryzen 7 9700X with 8 cores and 16 threads, Linux 6.18.50-2-lts.
The input is TensorFlow 2.21 release from [mold's benchmark suite](https://zenodo.org/records/21882261). Its version
script has 24 global patterns and a local `*`.

| Build | Buster revision | SHA-256 of buster-ld |
| --- | --- | --- |
| ref | [#6412 at 3269bcc77](https://github.com/buster14a/buster/commit/3269bcc776f59cbac8a3a45c5cabbe42c1c042ad) | `adbb84dfed78b1d5cd4d7c08edd196248418f387cf5afef58c80b964a9dd3c23` |
| head | [778e001fd](https://github.com/buster14a/buster/commit/778e001fd94deb5932d5d10c9cb8568c79816cbb) | `3a49552cc2214af34f9a9bcae9403ee096b5e8e8134c1df9257ace28beb38362` |

The parent of the change already links TensorFlow and implements the version precedence rules under test.
Buster main at `ba27ff747` could not finish this link. Both benchmark binaries used the project's staged
Clang 23.1.4 with the same Release options. The candidate was built from the working tree before committing.
The SHA-256 of `git diff --full-index 3269bcc77 778e001fd -- src` matches the benchmark tree's source diff
(`b97a116a1199df68e77871035857aa028810101812c472412337dc8ff0ea1621`).

## TensorFlow release

There are four pairs on CPU 2 and six pairs on the default eight lanes, alternating the order of the two
builds in successive pairs. The table shows medians for each build and their ratio. The linker reports
its own time and conversion phases with `--time`. The process time and user-mode counters come from `perf stat`.
Each comparison finished with `cmp` and SHA-256 of both outputs. The four final files and the profile output
all had SHA-256 `caeee8d32045cd27fc279a34fb8b1e03bc5738f94f6edfc9880f295813f73c52`.

### One lane pinned to CPU 2

| Median per link | Reference | Candidate | Ref / head |
| --- | ---: | ---: | ---: |
| Linker total, ms | 10648.45 | 2295.03 | 4.64× |
| Names, ms | 5168.89 | 500.24 | 10.33× |
| Exports, ms | 3690.88 | 6.27 | 588.33× |
| Elapsed including process overhead, ms | 10647.76 | 2296.00 | 4.64× |
| User cycles, billions | 57.70 | 11.40 | 5.06× |
| Instructions, billions | 333.68 | 30.08 | 11.09× |
| Branch misses, millions | 319.61 | 53.61 | 5.96× |

[Raw counters and times](single.log)

### Default eight lanes

| Median per link | Reference | Candidate | Ref / head |
| --- | ---: | ---: | ---: |
| Linker total, ms | 5813.36 | 1318.28 | 4.41× |
| Names, ms | 919.22 | 93.83 | 9.80× |
| Exports, ms | 3677.14 | 6.70 | 549.03× |
| Elapsed including process overhead, ms | 5901.88 | 1400.58 | 4.21× |
| User cycles, billions | 62.82 | 16.51 | 3.81× |
| Instructions, billions | 334.10 | 30.51 | 10.95× |
| Branch misses, millions | 322.47 | 56.44 | 5.71× |

[Raw counters and times](paired.log)

On eight lanes the candidate took 22.3% to 22.9% of the reference's linker time in each pair.
The names and exports phases together account for about 7.6% of the candidate's time using the phase medians.
Names includes all symbol decisions. Exports includes writing the export list from cached decisions.
Neither timer isolates matching. A separate [cycle profile](profile.log) attributed 15.15% of sampled
user cycles across threads to `foreign_link_script_match`. These cycles include the parallel part of the link
and have a different denominator from elapsed time.

The change removes the pattern loop from export collection. The name lanes check anchored patterns at the ends
of each name and use one vector scan for all required substrings. Table collisions only nominate candidates.
Plain substrings need a byte comparison at a hit. For more complex candidates the existing glob matcher runs
at most once per rule per name. A pattern with no usable literal takes that check directly. The per-name
decision occupies eight bytes of temporary storage when a script is present.

## Clang release control

Clang release uses no version script. Each row has twelve runs per build in six groups of four. The two orders alternate between ABAB and BABA, with A the reference. The linker totals below are medians, including the first run. The default selected one lane on this input.

| Placement and log | Reference, ms | Candidate, ms | Change | Output SHA-256 |
| --- | ---: | ---: | ---: | --- |
| [Default](clang-default.log) | 209.10 | 208.17 | -0.44% | `e5c3281a94cb7a2a82407971f2ce07a18922aa47c7f3318d0962e0d520ea8a41` |
| [One lane on CPU 2](clang-cpu2.log) | 209.17 | 209.09 | -0.04% | `e5c3281a94cb7a2a82407971f2ce07a18922aa47c7f3318d0962e0d520ea8a41` |
| [Eight lanes](clang-eight.log) | 77.40 | 77.21 | -0.26% | `e5c3281a94cb7a2a82407971f2ce07a18922aa47c7f3318d0962e0d520ea8a41` |

Both binaries produced identical files within each comparison. These controls describe one unscripted link. The project-wide 1% gate in [#6322](https://github.com/buster14a/buster/pull/6322) is still under development. For the default run the cleanup command passed two paths to `unlink` after the successful `cmp` and hashes. The files were removed separately. That log lacks the trailing process snapshot.

Use the TensorFlow loop below with `clang-release`, separate output names, and the order `ref head ref head head ref head ref` repeated three times. For the eight-lane run pass `--lanes=8` and leave the process unpinned.

## Other scripted links

For each input we linked once with each binary on the default lanes, using a fresh tmpfs output for each link. We recorded and compared SHA-256 before releasing the file. The reference ran first, so these checks do not estimate a speedup. The logs include each response file hash.

| Input and log | Lanes | Bytes | SHA-256 for both builds |
| --- | ---: | ---: | --- |
| [blender-release](blender-release.log) | 1 | 260266248 | `9ccab9184fa84e342c5b28e52d095acf33f46221a9ad964149895f27825ea17f` |
| [firefox-release](firefox-release.log) | 8 | 238100120 | `627d85da53bd3325408f79d8c529bde85e7784515962a984336328bc45ece37c` |
| [blender-debug](blender-debug.log) | 1 | 2639134240 | `7d8fbbb093b37d5d1630ff46972f291c2635caf58e9c2bbebb4ec46a74297509` |
| [firefox-debug](firefox-debug.log) | 8 | 2545327688 | `665bec9d3c4f4152874a74eb541b7a9ff4246b25400727348618ceec5fc1f545` |
| [tensorflow-debug](tensorflow-debug.log) | 8 | 10246382192 | `fc23d2c76ac8dee6cfb729cedf5537060f391ba56912601acbbadb6c6a9f66fc` |

Run the following inside a separate locked shell for each input with `d` and `suite` as below. Use an unused tmpfs path for `out`.

```sh
cd "$suite/$input"
sha256sum rsp
for arm in ref head; do
    "$d/$arm-ld" @rsp --time -o "$out"
    stat -c "bytes %s" "$out"
    openssl dgst -sha256 -r "$out"
    unlink "$out"
done
```

## Reproduce the measurement

Build each revision in its own checkout. Use the same compiler, ISA and debug settings for both.
Run each build, test and paired comparison in a separate grant on benchpress.

```sh
export EXCLUSIVE_OWNER=codex-6372 EXCLUSIVE_TITLE="Version script pattern matching"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6372
lock=$HOME/buster-fast-bench/exclusive.sh
BUSTER_DEBUG_INFO=0 BUSTER_HOST_ARCH=znver5 "$lock" timeout -k 5 115 \
    ./build.sh --config Release --target compiler --target buster-ld
```

Save the binaries in an empty working directory as `ref-ld` and `head-ld`. Set `suite` to the unpacked suite.
The SHA-256 hashes for `tensorflow-release` are `d16473469df2206cef22a8f336b3e6be6a4d6187d3e5bf623d46d8e50ccc510e`
for `rsp` and `dbae6e8aa046a5ca931e62dcf1def0cff4a5aed02cf2c28c776dedfefc495066` for `tf_version_script.lds`.
Inputs were on btrfs and outputs on tmpfs. The two TensorFlow release output paths already held files from
an earlier check. All recorded rounds are included. In each hold the log includes the busiest processes and
`/proc/loadavg` at entry and exit, except for the cleanup error noted above. Queue messages are omitted and local binary paths shortened.
Use fresh output names on a shared machine.

```bash
export d=$PWD suite
for mode in default cpu2; do
    "$lock" timeout -k 5 115 bash -ec '
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
        cat /proc/loadavg
        cd "$suite/tensorflow-release"
        rounds=3
        pin=()
        lanes=()
        if [[ $1 == cpu2 ]]; then
            rounds=2
            pin=(taskset -c 2)
            lanes=(--lanes=1)
        fi
        for ((i=0; i<rounds; i++)); do
            for arm in ref head head ref; do
                "${pin[@]}" perf stat -e cycles:u,instructions:u,branch-misses:u -- \
                    "$d/$arm-ld" @rsp --time "${lanes[@]}" -o "/dev/shm/tf-6372-$arm"
            done
        done
        cmp /dev/shm/tf-6372-{ref,head}
        sha256sum /dev/shm/tf-6372-{ref,head}
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
        cat /proc/loadavg
    ' bash "$mode"
done
```

For the profile, in `tensorflow-release` run the following in a separate locked shell.

```sh
perf record -q -e cycles:u -F 2000 -o "$d/near.data" -- "$d/head-ld" @rsp --time -o /dev/shm/tf-6372-prof
sha256sum /dev/shm/tf-6372-prof
perf report --stdio --no-children --sort symbol -i "$d/near.data" --percent-limit 0.01
objdump -d --disassemble=foreign_link_script_match "$d/head-ld"
perf annotate -i "$d/near.data" --stdio -s foreign_link_script_match --percent-type local-period | sort -nr | head -22
```

[profile.log](profile.log) retains the relevant symbols and vector instructions. The three `vpermb` table
lookups and `vptestmb` operate on 64 starts at a time. The masked loads bound the last block.
[The busiest instructions](annotate.log) are in the inlined glob verification loop, including comparisons
with `?` and `*` and the input byte. This is the remaining cost of checking candidates for multi-part patterns.
The annotation was read back separately from the same profile. The raw perf data and linked images stay out of this record.

## Replay the generated scripts

The input comes from [the #6363 compatibility check](../linker-suite-compat-6363-2026-12-24/README.md#version-scripts-buster6412).
The uncompressed TSV has SHA-256 `eecb0f2ac1b72801ca4094467f85de1e23c47f0eefd5f493aa9784881ccab583`.
In the following commands `record` is this directory and the two linker paths are absolute. Use an empty working directory.

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror "$record/replay.c" -o check
xz -dc "$record/../linker-suite-compat-6363-2026-12-24/version-scripts.tsv.xz" | ./check "$ref" "$head"
```

All **1,500 shared libraries matched byte for byte**. The reference ran on one lane. The candidate alternated
one and three lanes. This replays the scripts on a six-symbol PIC object compiled once with Clang 22.1.8.
The comparison covers the entire ELF file, including the version definitions and the dynamic symbol table.
The earlier experiment established where GNU ld, lld and mold agree. This replay compares the two Buster builds
on all cases, including the 96 on which the other linkers disagreed.

The replay ran on Linux x86-64 in the development container. It used the 9700X reference binary and a local
Release candidate built with Clang 22.1.8, native architecture, no debug information
(SHA-256 `3ad81e50bf3ed9497d4799aaeea9b27d104eda35c02806747134f11f438c08d1`).
All timing results above use the two Clang 23.1.4 binaries on the 9700X.

## Other checks

- The candidate passed `build/compiler test-foreign --cross-check` and `build/compiler test-foreign-corpus`
  on the 9700X. There were 5,436 version pattern checks, 12,679 command driver checks and 412 corpus checks.
- The pattern tests include 4,096 generated comparisons with libc `fnmatch` and bounded names ending at
  an inaccessible page. Replacing the next block with zeros in both lookahead permutes in a temporary build
  caused 15 failures with seed 6372.
- A local vector build with `BUSTER_SANITIZER=address BUSTER_SANITIZER_OPTIMIZATION=1` passed
  `ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 build/compiler test-foreign --seed 6372`.
  It enables address, undefined behaviour and bounds checks.
