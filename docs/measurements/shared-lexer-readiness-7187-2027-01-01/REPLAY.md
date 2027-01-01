# Replaying the readiness experiment

## Check the data without the 9700X

Run from this directory in a Git checkout of buster-performance with the [earlier record](../shared-lexer-7187-2027-01-01/REPLAY.md) beside it. Use GNU Make, GNU patch, GNU coreutils, GNU sed, a C17 compiler and Python 3.12 or newer. No source modifications are needed.

```sh
make replay
```

[The Makefile](Makefile) verifies the files and the pinned original reader. It selects the original startup, child and sweep routines and applies [this adaptation](tools/reader.patch) to the temporary copy. It loads the [pair registry](pairs.tsv), checks active placement coverage, preflight and postflight, all executable hashes against the manifests, stack padding, command lines, individual copy identities, both orders, times under lock and raw closing receipts. It keeps `wf_c_analyze.py` and `build_sweeps_index.py` unchanged. The additional [C checker](tools/startup.c) independently reads the repeated samples, recomputes the medians, compares the integer products with the exact 101/100 boundary and compares the integer fault difference with zero. A successful replay means the tables are reproducible. [The decisions](tables/startup.tsv) include failures.

For a separate clean replay of the [token observation](token/README.md), use its own Makefile. The probe driver builds must never be timed.

## Build the selected program and control directly

From this record set `rec=$PWD` and set `BUSTER` to an absolute path to the Git checkout containing [f52284f647](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1). Use the [pinned build toolchain](build/packed.log) with upstream LLVM 23.1.4 first on PATH. The following two-core build needs only the Buster checkout and this record's `build/` directory. Where the owner's queue is installed, run the Make command through `cores -n 2 --` with the title and link below.

```sh
rec=$PWD
work=$(mktemp -d)
cd "$work"
make -j2 -f "$rec/build/release.mk" BUSTER="$BUSTER" all
```

The [new clean build](build/replay-t4.log) reproduced all 16 executables and the alternative CRT executable. [The release recipe](build/release.mk) verifies the source tree ID and [inputs](build/release.sha256), applies [the original packed C patch](build/lexer.patch) offline and takes its driver flags from that archive. The new changes are the two linker scripts and the symbol order profiles. The shared optimizer imports the lexer. The control restores its private scanner and the corresponding private optimizer block profile, reusing the very same direct object. It checks eight [shared binaries](build/t4s.sha256), eight [matched binaries](build/t4p.sha256), the [alternate CRT entry](build/ordinary.sha256) and the number of lexer cores per image. Different static C libraries or compiler releases can change executable hashes.

The short jobs retain stock ASLR and argument padding. Give `t4s:cc t4s:shared t4p:cc t4p:embed` to the placement checker. Stage `t4s/pPAD/buster-cc` and `t4p/pPAD/buster-cc` under `bins` and the two checksum manifests at the stage root. For the matched pair the two commands are `WORKLOADS=ctest220,tiny bash tools/small run tuned0 t4p t4s 0` and `WORKLOADS=ctest220,tiny bash tools/small run tuned2 t4p t4s 2`.

## Rebuild the frozen programs

The [earlier record](https://github.com/buster14a/buster-performance/tree/ec0f610c085e/docs/measurements/shared-lexer-7187-2027-01-01) holds the [complete shared lexer patch](../shared-lexer-7187-2027-01-01/build/lexer.patch), [placement profiles](../shared-lexer-7187-2027-01-01/build/lean-profiles), [private profile](../shared-lexer-7187-2027-01-01/build/paired-profile), [link order](../shared-lexer-7187-2027-01-01/build/pack-order) and [launcher sources](../shared-lexer-7187-2027-01-01/tools). Their checksums are verified on replay. The source checkout must contain Buster commit `f52284f6477a5f5e152c898d10e7bf29f80410f1`, tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`.

On the build host with the [recorded toolchain and start files](build/packed.log), start in this directory and set `BUSTER` to an absolute Git checkout path. Put upstream LLVM 23.1.4 first on PATH. Use the owner's physical-core queue where installed, two slots for each compiler build. Run one command per grant. `packed` builds directly from a new archive, `paired` verifies and reuses the newly built plain objects. New compiles in other directories can change the debug information of intermediate files. [The executable checks](REPRODUCTION.md) remain exact.

```sh
rec=$PWD
work=$(mktemp -d)
cd "$work"
export CORES_TITLE="Buster #7187 readiness replay" CORES_LINK=https://github.com/buster14a/buster/issues/7187
cores -n 2 -- make -f "$rec/Makefile" BUSTER="$BUSTER" packed
cores -n 2 -- make -f "$rec/Makefile" BUSTER="$BUSTER" paired
cores -n 2 -- make -f "$rec/Makefile" BUSTER="$BUSTER" originals
cores -n 1 -- make -f "$rec/Makefile" BUSTER="$BUSTER" inputs
```

The timing tools came from the [Debian 13 toolchain](token/toolchain.txt) with the same upstream LLVM 23.1.4. The mini PC and the benchmark host produced different hashes for the dynamically linked mapping probe. Only the exact Debian timer and launcher were used. In a fresh working directory on that build host run

```sh
make -f "$rec/Makefile" BUSTER="$BUSTER" instruments
```

This verifies the published hashes of the C tools and the replay version of the startup controller. Only the experiment owner name changes in the lock wrapper and sweep setup. Copy the resulting `stage/` tree into a new private directory on the 9700X. Add the entire verified `wavefront-inputs/` tree there without its Git metadata. Under `bins/` copy each `ARM/pPAD/buster-cc`, keeping its path. Use `lab/` for packed and paired, `refs/` for cc, opt, base, embed and embed2. The direct driver commands take `-O0`. The original optimizer takes `-O2`, and every combined optimizer command takes `--wf-opt -O2`.

Use [the layout instructions](LAYOUTS.md) for the later re-links and matched controls.

## Repeat the short tests

Use only the designated machine. Run the following in the staging root. Each tool takes its own lock, or is explicitly wrapped by `tools/hold`. Every attempt runs on CPU 2 with the SMT sibling offline. The lock wait precedes the timed command and each hold has a 110-second timeout. The commands below include the separate, untimed child profiles.

```sh
set -eu
mkdir -p checks holds small sweeps counters work
bash tools/hold setup bash tools/setup
bash tools/hold places-match bash places-script tools/places checks bins packed:cc packed:shared paired:cc paired:embed
bash tools/hold places-originals bash places-script tools/places checks bins cc:cc base:cc embed:cc embed2:cc embed2:embed opt:opt
WORKLOADS=ctest220,tiny bash tools/small run replay2 paired packed 2
WORKLOADS=ctest220,tiny bash tools/small run replay0 paired packed 0
bash tools/hold matched-setup bash tools/matched-diagnostics
for level in 0 2
do
    for name in packed paired
    do
        bash tools/hold map-$name-$level bash tools/map-faults "$name" "$level"
    done
    bash tools/hold units-$level-0 bash tools/match-children "$level" 0
done
for n in 1 56 216 220
do
    bash tools/hold file-$n bash tools/match-trace "$n"
done
```

For each subsequent row of [pairs.tsv](pairs.tsv), stage the corresponding binaries and hashes and use the registered pair name, base, candidate and level as the four arguments after `run`. Validate both hot lists with `places-script` first. The exact [per-run receipts](holds) also show the timing command, load and busiest processes. On the recorded run the setup of the input tree and the original drivers used separate grants, and diagnostic holds interleaved with the comparisons.

The launcher's own safety checks compare the tiny source and 220 unbatched objects on all copies of the input programs before and after timing. These checks cover only the two startup workloads. Broader equivalence and corpus experiments wait on both startup tests.

The benchmark writes fresh output. For each order a set has four files in the original two-order schedule. Use two sets, 25 measured rounds, and the second of two successive runs. A first between-files estimate strictly above 1.01 requires a fresh four-set run, which decides. There is no discretionary retry for faults. For each workload and pad, sum the differences between the per-copy, per-order fault medians and divide by four times the deciding number of sets and the number of launches (one or 220). Any positive numerator fails. The files and rounds intervals are descriptive. A new measurement on different physical pages can differ.

## What was retained

`<STAGE>`, `<WORK>` and `<HOME>` abbreviate paths. The original absolute file-list digest, used in every command, and the redacted list digest are separate. Process usernames and other sessions' lock waits are omitted. Fault addresses outside the static ranges are represented by `<dynamic>`. Program files, compiler objects, corpus contents and perf data are excluded. Scripts, receipts and hashes describe their construction. Existing Buster code, patches and data keep their notices. Original additions use [Apache-2.0 WITH LLVM-exception](../../../LICENSE). The external inputs keep [their respective terms](../../../THIRD_PARTY_NOTICES.md).
