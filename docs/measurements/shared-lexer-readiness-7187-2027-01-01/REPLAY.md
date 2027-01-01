# Replaying the readiness experiment

## Check the data without the 9700X

Run from this directory in a Git checkout of buster-performance with the [earlier record](../shared-lexer-7187-2027-01-01/REPLAY.md) beside it. Use GNU Make, GNU patch, GNU coreutils, GNU sed, a C17 compiler and Python 3.12 or newer. No source modifications are needed.

```sh
make replay
```

[The Makefile](Makefile) verifies the files and the pinned original reader. It selects the original startup, child and sweep routines and applies [this adaptation](tools/reader.patch) to the temporary copy. It loads the [pair registry](pairs.tsv), checks active placement coverage, preflight and postflight, all executable hashes against the manifests, stack padding, command lines, individual copy identities, both orders, times under lock and raw closing receipts. It keeps `wf_c_analyze.py` and `build_sweeps_index.py` unchanged. The additional [C checker](tools/startup.c) independently reads the repeated samples, recomputes the medians, compares the integer products with the exact 101/100 boundary and compares the integer fault difference with zero. A successful replay means the tables are reproducible. [The decisions](tables/startup.tsv) include failures.

The [qualification reader](tools/decide.c) uses the [explicit comparison list](comparisons.tsv). For each full sweep it checks the first raw samples, any mandatory retest, the ratio of sums of per-copy medians and the exact `100 × head > 101 × base` test. It checks all 16 startup decisions and all 64 corpus decisions per row. On an incomplete campaign it marks missing comparisons PENDING. Partial and duplicate sets are errors. `make replay REQUIRE_PASS=1` also requires a PASS for every row in the [qualification table](tables/qualification.tsv). This tests the per-workload limits in the preceding report. Read [the individual-file results](FAULTS.md) separately.

The [archive index](ARCHIVED.tsv) points to raw samples preserved in Git history. [The restore step](tools/restore) uses a temporary working directory and index and fetches missing archive commits and blobs from origin as needed. It verifies the paths, sizes, Git IDs and SHA-256 hashes before running the calculations. Your branch, index and working files stay in place.

## Regenerate the linker inputs independently

The four files in [build/release](build/release) used by `release.mk` completely specify the link on this toolchain. The [independent C reconstruction](tools/layout.c) derives them again from ELF objects. It uses no timing results and does not consult the four expected files. With the full record on disk, run in the directory containing the freshly built `t4s` and `t4p`

```sh
make -f "$rec/build/release.mk" check-layout
```

This checks the SHA-256 values of the compilers before it starts. [All four outputs matched](checks/static/regenerate.log). The inputs are the compilation units before linking, the existing rank lists for each compiler, the API header, lexer source and [ownership list](checks/static/ir-owners.txt), and a [linker template](build/template.ld). The IR inventory comes from the earlier record's `tools/source-proof` on the same patch. Use its `tools/abi` on the full frozen source tree and the new build to repeat the record-layout check. The command above only needs the release files, the C tool and the recorded IR inventory.

The pinned ordered objects have named function sections. Follow the emitted direct branch relocations from lexer API roots and separately mark the include path. Keep cold, trained and include-related groups in that order. The last two groups are ranked so hotter functions are close to optimizer text, with lexical tie-breaking. Keep the two mode-specific startup groups and the rest of each rank order. Read the references to named, read-only sections from the same objects. For the optimizer also consider startup and the first 75 ranked names. Shared and private builds use the same generator. The resulting section lists select real input sections in the linker template. This is a deterministic check on the frozen inputs. Other toolchains may change section names or the form of branches.

### Check static ownership and specialization

In a temporary verification directory, place each set of programs under its recorded name in `bins`. Use regular files for these copies. Also put the two `t4s/p0` objects and `embed/p0/cc.o` at the same relative paths. `source` points to the patched build root and `prior` to the [earlier record](../shared-lexer-7187-2027-01-01).

```sh
bash "$prior/tools/symbols" "$PWD/bins" t4s "$source" "$PWD/elf" > symbols.log
bash "$prior/tools/specialization" "$PWD/bins" "$PWD/special" "$source" t4s > specialization.txt
cmp "$PWD/special/closure" "$rec/checks/static/t4s/closure"
awk -F '\t' 'NR>1 && $4==1 {print $2}' "$prior/checks/linked-lexer.tsv" | LC_ALL=C sort -u > expected
for pad in 0 528 1056 1584 2112 2640 3168 3696
do
    awk 'NR==FNR{need[$1]=1;next} $4 in need {print $4}' expected "$PWD/elf/names-$pad" | LC_ALL=C sort | cmp expected -
done
```

This checks every one of the 132 names and catches a duplicate, a missing entry or an additional out-of-line copy of a named scanning path. The tools also inspect hidden interfaces, direct branches from both compilation units, object tables and references to fixed storage. The checks of program output and execution have separate receipts.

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

The short jobs retain stock ASLR and argument padding. Stage `t4s/pPAD/buster-cc` and `t4p/pPAD/buster-cc` under `bins` and the two checksum manifests at the stage root. The [complete startup commands](#compare-the-selected-layout-to-all-references) run each primary pair once.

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

### Compare the selected layout to all references

Run from the same private benchmark stage after the startup setup in the preceding section. The jobs take their own holds. Settings apply to every offset, to both sides, with the same corpus and instrument hashes. Always start a new campaign in a fresh stage. Never wrap a series in an exclusive hold.

```sh
bash tools/hold places-t4 bash places-script tools/places checks bins t4s:cc t4s:shared t4p:cc t4p:embed
WORKLOADS=ctest220,tiny bash tools/small run tuned0 t4p t4s 0
WORKLOADS=ctest220,tiny bash tools/small run tuned2 t4p t4s 2
WORKLOADS=ctest220,tiny bash tools/small run paired0 paired t4s 0
WORKLOADS=ctest220,tiny bash tools/small run paired2 paired t4s 2
WORKLOADS=ctest220,tiny bash tools/small run original0 cc t4s 0
WORKLOADS=ctest220,tiny bash tools/small run original2 opt t4s 2
WORKLOADS=ctest220,tiny bash tools/small run embed0 embed t4s 0
WORKLOADS=ctest220,tiny bash tools/small run embed2 embed2 t4s 2
WORKLOADS=ctest220,tiny bash tools/small run packed0 packed t4s 0
WORKLOADS=ctest220,tiny bash tools/small run packed2 packed t4s 2
WORKLOADS=ctest220,tiny bash tools/small run fresh0 base t4s 0
jq -e -s 'length==176 and all(.[]; .deciding_faults_delta <= 0 and (.deciding_over_1pct == false))' \
   small/runs/{{tuned,paired,original,embed,packed}[02],fresh0}/*/p*/decision.json
```

The [comparison list](comparisons.tsv) names every pair in order. The original optimizer uses `-O2` and every combined program adds `--wf-opt` on that route. The previous A6 comparison is direct only. The order of arrival at the lock may vary. Preflight and postflight are mandatory. Rebuild and recheck all executable digests before each new campaign. Only continue to full equivalence once startup passes.


## Fresh-set sensitivity

After the matched comparisons, use the same staged tools for the previous record's extra-copy checks. Only the two pair identifiers change. Run the controllers outside a hold because they acquire one per comparison.

```sh
for script in worst-copy wide-interval
do
    sed -e 's/packed0/tuned0/g' -e 's/packed2/tuned2/g' "tools/$script" > "tools/$script-t4"
    python3 -B "tools/$script-t4" tuned0
    python3 -B "tools/$script-t4" tuned2
done
```

[The supplemental table](tables/supplement.tsv) covers the slowest deciding placement per matched job and every other matched placement whose initial 95% wall interval crossed 1.01. Each check used eight new four-file sets, except optimized ctest220 with four to limit the time under the lock. The initial result still decides. The script for [individual files](FAULTS.md) uses a separate, untimed protocol.

## What was retained

`<STAGE>`, `<WORK>` and `<HOME>` abbreviate paths. The original absolute file-list digest, used in every command, and the redacted list digest are separate. Process usernames and other sessions' lock waits are omitted. Fault addresses outside the static ranges are represented by `<dynamic>`. Program files, compiler objects, corpus contents and perf data are excluded. Scripts, receipts and hashes describe their construction. Existing Buster code, patches and data keep their notices. Original additions use [Apache-2.0 WITH LLVM-exception](../../../LICENSE). The external inputs keep [their respective terms](../../../THIRD_PARTY_NOTICES.md).
