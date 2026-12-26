# Reproducing the binaries

The reference is [buster at 1ddb37ed](https://github.com/buster14a/buster/tree/1ddb37edc713020b4f1896cc5f138817dfd163ff). Use a clean checkout named `buster` next to a disposable copy of this record named `experiment`. Run the following in one Bash session from `experiment`. Write into a new copy to keep the original evidence intact. This is a set of commands for a one-off experiment. All the instrumentation, transformations, fixtures and statistics are in C.

## Toolchain and inputs

I used the repository's pinned CI Clang 23.1.4 (LLVM `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`) on Debian amd64 with GNU ld 2.44, glibc 2.41-12+deb13u4 and GCC 14.2.0-19. Use the repository's `session-toolchain stage` and put its returned directory first on PATH. The compiler builds use the recorded host vector flags and the driver-specific tuning options in the pinned source. A plain Zen 5 architecture flag selects different code. No profile-guided optimizations or corpus-specific training are involved.

```bash
cd ../buster
test "$(git rev-parse HEAD)" = 1ddb37edc713020b4f1896cc5f138817dfd163ff
BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags >../experiment/zen5
clang -O2 tools/ci/fetch-pinned.c -o ../experiment/fetch-pinned
../experiment/fetch-pinned wavefront ../experiment/wavefront-inputs
cd ../experiment
tr '\0' '\n' <zen5 |cmp data/zen5.flags -
```

The source directories, project flags, test order and discovery of system includes come from `wf_bench_corpora.c` at this same revision. The compiler under test is statically linked. Its **input** system headers come from the measurement machine, including the Clang 23.1.1 resource directory, SDKs and GUI headers. Match the independent hashes under [data/host.txt](data/host.txt) with `bin/wf_bench --corpora check` inside the lock. A different header set defines a new experiment even with the same project release.

```bash
set -euo pipefail
export LC_ALL=C
mapfile -d '' -t zen < zen5
read -r -a flags < <(sed -n 's/^buster-wf-cc compile //p' ../buster/tools/wavefront/drivers.flags)
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' ../buster/tools/wavefront/drivers.flags)
mkdir -p bin data obj asm raw matched pads tables tests
```

## Rebuild independent overlays

Each diff applies directly to the reference, including combined and instrumented variants. Copy just the affected files into each overlay so the include path order is explicit. No generated table contains user source or decisions specific to a benchmark. Both generators compile the target's own operation rules.

```bash
for d in patches/*.diff; do
    n=$(basename "$d" .diff)
    sed -n 's|^--- a/||p' "$d" | while read -r path; do
        mkdir -p "$n/$(dirname "$path")"
        cp "../buster/$path" "$n/$path"
    done
    patch --batch -s --fuzz=0 -p1 -d "$n" < "$d"
done
for name in rulegen emitgen; do
    clang "${zen[@]}" -O2 -Wall -Wextra -Werror -Wno-unused-function -I../buster/src "lab/$name.c" -o "bin/$name"
    "bin/$name" >"lab/$name.h"
done
```

```bash
clang -O2 -Wall -Wextra -Werror ../buster/tools/wavefront/wf_bench.c -o bin/wf_bench -lm
clang -O2 -Wall -Wextra -Werror ../buster/tools/wavefront/wf_gates.c -o bin/wf_gates
for name in counters detail pair uncore ioexec prove; do
    src=$name
    extra=()
    case $name in
        counters) src=sample;;
        detail) src=sample; extra=(-DBUSTER_DETAIL);;
        uncore) extra=(-march=x86-64-v4);;
    esac
    clang -O2 "${extra[@]}" -I../buster/tools/wavefront "lab/$src.c" -lm -o "bin/$name"
done
cp bin/counters bin/sample
for n in align attribution budget calibration compare coverage deeper deltas dram fold frontier iosummary reach traffic include-path profile pagestats model contest recount contrast bottom ranges classes effects reuse elision; do
    clang -std=gnu11 -O2 -Wall -Wextra -Werror -Wno-unused-function "lab/$n.c" -lm -o "bin/$n"
done
clang -O2 lab/challenges.c -o bin/challenges
cp bin/pair bin/group
clang -O2 -Wall -Wextra -Werror -DBUSTER_UNIT_TIMES -I../buster/tools/wavefront lab/pair.c -lm -o bin/split
clang -O2 -Wall -Wextra -Werror lab/nested.c -o bin/nested
clang -O2 -DBUSTER_NESTED=1 -I../buster/tools/wavefront lab/prove.c -lm -o bin/tree-check
clang -O2 -Wall -Wextra -Werror lab/spelltest.c -o bin/spelltest
clang -O2 -DBUSTER_SPELL=1 -I../buster/tools/wavefront lab/prove.c -lm -o bin/spell-check
clang -O2 -Wall -Wextra -Werror lab/late.c -o bin/late
clang -O2 -DBUSTER_LATE=1 -I../buster/tools/wavefront lab/prove.c -lm -o bin/late-check
```

The historical `bin/sample` was the first reader, before adding whole-CPU counting. Its only uses were the zero-repetition work and object census and the task-only PMU cross-check. The current reader has the same default mode. No all-in estimate uses the original reader's task counts. The first screens through `guard-cold` used `bin/pair` with four slots total. Before testing larger replications I corrected its printed label index to cycle over the four source names (`exe[j & 3u]`, previously `exe[j]`). Every earlier recorded index was in 0–3. The included version doubles as `bin/group` in the subsequent receipts.

The following builds the unpadded drivers. Set `RUN` to a space-separated subset of the specifications for a partial replication. The bulk name prototype is called `ledger2` in the untimed checks and `ledger` on the placement grid.

```bash
for spec in ${RUN:-buster-wf-cc:../buster strict work:probe stwork:strict:probe stage ststage paths stpaths:strict:paths rank rule edge circuit guard ledger2:ledger rates2:rates strates2:strict:rates words packet seals stseals:strict:seals feed fd stfd:strict:fd drawer folio arch window vault bank mcstock mcdrawer mcfolio mcarch stripe rows strows:strict:rows rowone:rows strowone:strict:rows sysio stsysio deferred bill stbill:strict:bill plane dispatch stdispatch:strict:dispatch slot slotall:slot slots join duet mcduet sleeve mcsleeve relay ordinal frames tally sttally:strict:tally density:stage stdensity:ststage sealed sealedsys sealedwork:sealed:probe descent descentcheck:descent stairs ststairs:strict:stairs quotient qcheck:quotient spelling stspelling:strict:spelling inset region mcregion ridge mcridge shelf mcshelf catalog catcheck:catalog requests strequests:strict:requests pending pendingcheck:pending demand stdemand:strict:demand atlas pointer:atlas atlascheck:atlas mcatlas:mcatlas:atlas hinge weave shapecheck:weave mchinge:mchinge:hinge mcweave:mcweave:weave berth separate:berth adrift:berth mcberth drain tidal:tidal:berth}; do
    IFS=: read -r binary src more <<< "$spec"
    src=${src:-$binary}
    ccfile=../buster/tools/wavefront/wf_cc.c
    if test -f "$src/tools/wavefront/wf_cc.c"; then ccfile="$src/tools/wavefront/wf_cc.c"; fi
    extra=()
    if test -n "$more"; then extra+=("-I$more/src"); fi
    case $binary in
        separate) extra+=(-DBUSTER_UNIT_PRELOAD=0);;
        adrift) extra+=(-DBUSTER_UNIT_FALLBACK=1);;
        pointer) extra+=(-DBUSTER_ATLAS_INDIRECT=1);;
        atlascheck) extra+=(-DBUSTER_ATLAS_CHECK=1);;
        shapecheck) extra+=(-DBUSTER_SHAPE_CHECK=1);;
        density|stdensity) extra+=(-DBUSTER_PROFILE_OPS=1);;
        descentcheck) extra+=(-DBUSTER_DEMAND_CHECK=1);;
        catcheck|pendingcheck) extra+=(-DBUSTER_CATALOG_CHECK=1);;
        qcheck) extra+=(-DBUSTER_QUOTIENT_CHECK=1);;
        rowone|strowone) extra+=(-DBUSTER_STRIPE_MIN=1);;
        slotall) extra+=(-DBUSTER_SLOT_KEEP=0);;
    esac
    clang "${zen[@]}" "${flags[@]}" -I"$src/src" "${extra[@]}" -I../buster/src -I../buster/tools/wavefront -Ilab "$ccfile" -o "bin/$binary" "${link[@]}"
    sha256sum "bin/$binary"
done
```

## Position control

The reference gets the released pad object and the matching hot-entry constant. For a candidate, the assembler output is relinked with the same ISA flags. The extra bytes inserted by `bin/align` are between functions, before a symbol's `.type`. A successful pass puts all seven watched entries at the reference's low 12 bits. There is no padding executed at those boundaries. See `data/*.shifts` and `data/*.layout`. An empty shifts file means no intervention. Layout inside functions and of other code can still change. Keep base and candidate in the same experiment.

Set `VARIANTS` for a subset, for example `VARIANTS='base strict feed stfeed'`. Set `ONLY_PADS=0` for just the traffic maps and the unreplicated mechanism studies. The full builds can take hours. The original 3168 placement can be requested the same way to reproduce the collision. Check the distinct-placement set before timing any comparisons. The base and strict grids serve different questions.

```bash
all='0 528 1056 1584 2112 2640 3232 3696'
short='0 528 1584 3232'
for name in ${VARIANTS:-base strict sleeve stsleeve rank strank circuit stcircuit guard stguard drawer stdrawer ledger stledger words stwords feed stfeed packet stpacket stripe ststripe folio stfolio defer stdefer plane stplane relay strelay ordinal stordinal frames stframes descent stdescent quotient stquotient region stregion catalog stcatalog pending stpending atlas statlas hinge sthinge weave stweave berth stberth window vault}; do
    group=$short
    case $name in base|strict|rank|drawer|folio|sleeve|region) group=$all;; window|vault) group=0;; esac
    if test -n "${ONLY_PADS:-}"; then group=$ONLY_PADS; fi
    src=$name
    ref=base
    extra=()
    case $name in
        base) src=../buster;;
        strict) ref=strict;;
        stdrawer|stfolio|stsleeve|strelay|stregion) ref=strict;;
        stweave) ref=strict; extra=(-Iweave/src);;
        stberth) ref=strict; extra=(-Iberth/src);;
        stripe) ;;
        st*) ref=strict; src=strict; extra=("-I${name#st}/src");;
    esac
    case $name in defer) src=deferred;; stdefer) extra=(-Ideferred/src);; esac
    ccfile=../buster/tools/wavefront/wf_cc.c
    if test -f "$src/tools/wavefront/wf_cc.c"; then ccfile="$src/tools/wavefront/wf_cc.c"; fi
    for n in $group; do
        x=$name-$n
        cmd=(clang "${zen[@]}" "${flags[@]}" -DBUSTER_WF_HOT_PAD_BYTES="$n" -I"$src/src" "${extra[@]}" -I../buster/src -I../buster/tools/wavefront -Ilab)
        clang -DWF_PAD_BYTES="$n" -c ../buster/tools/wavefront/wf_pad.c -o "asm/$name-pad$n.o"
        if test "$name" = "$ref"; then
            "${cmd[@]}" -c "$ccfile" -o "obj/$x.o"
            clang "asm/$name-pad$n.o" "obj/$x.o" -o "pads/$x" "${link[@]}"
            if test "$n" = 0; then "${cmd[@]}" -S "$ccfile" -o "asm/$x.s"; fi
        else
            "${cmd[@]}" -S "$ccfile" -o "asm/$x.s"
            cp "asm/$x.s" "matched/$x.s"
            for i in {0..10}; do
                clang "${zen[@]}" -Wno-unused-command-line-argument "asm/$name-pad$n.o" "matched/$x.s" -o "pads/$x" "${link[@]}"
                if test "$i" = 0; then cp "pads/$x" "raw/$x"; fi
                if bin/align "pads/$ref-$n" "pads/$x" "matched/$x.s" "matched/$x.next"; then break; else test $? = 3; fi
                mv "matched/$x.next" "matched/$x.s"
                test "$i" -lt 10
            done > "data/$x.shifts"
        fi
        sha256sum "pads/$x"
    done
    if test "$group" != 0 && test "$name" != "$ref" && test -z "${ONLY_PADS:-}"; then
        bin/wf_bench --check-placements $(printf "pads/$ref-%s " $group) ::: $(printf "pads/$name-%s " $group) >"data/$ref-$name.layout" 2>&1
    fi
done
```

## Dynamic traffic maps

This is required for `bin/traffic`. I used libZydis 4.1.1 and libZycore 1.5.2. The exact Debian package paths and hashes are in [data/zydis.sha](data/zydis.sha), one path followed by its SHA-256 per line. Extract the four verified packages under `zydis` with `dpkg-deb -x`. Install into the build directory, outside the measurements. The labeled reference must reproduce .text byte for byte before building the instrumented copies. The generated maps are large and deterministic, so this record retains their hashes.

```bash
export LD_LIBRARY_PATH="$PWD/zydis/usr/lib/x86_64-linux-gnu"
mkdir -p dyna
clang -Izydis/usr/include -L"$LD_LIBRARY_PATH" -Wall -Wextra -Werror -Wno-unused-function -O2 lab/dynamic.c -lZydis -lZycore -lm -o bin/dynamic
for arm in base strict; do
    prog=$arm-0
    source=asm/$prog.s
    tmp=dyna/$prog
    bin/dynamic "$source" "$tmp.lab.s"
    clang "${zen[@]}" -Wno-unused-command-line-argument "asm/$arm-pad0.o" "$tmp.lab.s" -o "$tmp.lbl" "${link[@]}"
    objcopy -j .text -O binary "pads/$prog" "$tmp.main"
    objcopy -j .text -O binary "$tmp.lbl" "$tmp.bytes"
    cmp "$tmp.main" "$tmp.bytes"
    bin/dynamic "$source" "$tmp.tr.s" "$tmp.lbl" "$tmp.map" 2>"$tmp.labels"
    sort -u "$tmp.labels" >"data/widths-$arm.tsv"
    clang "${zen[@]}" -Wno-unused-command-line-argument "asm/$arm-pad0.o" "$tmp.tr.s" -o "bin/dy$arm" "${link[@]}"
done
sha256sum -c data/dyna.sha
export LD_LIBRARY_PATH="$PWD/zydis/usr/lib/x86_64-linux-gnu"
mkdir -p dyna
clang -Izydis/usr/include -L"$LD_LIBRARY_PATH" -Wall -Wextra -Werror -Wno-unused-function -O2 -DBUSTER_CODE_STREAM=1 lab/dynamic.c -lZydis -lZycore -lm -o bin/chron
for arm in base strict; do
    prog=$arm-0
    source=asm/$prog.s
    tmp=dyna/$prog
    bin/chron "$source" "$tmp.ch.s" "$tmp.lbl" "$tmp.chm" 2>"$tmp.chlabels"
    cmp "$tmp.map" "$tmp.chm"
    clang "${zen[@]}" -Wno-unused-command-line-argument "asm/$arm-pad0.o" "$tmp.ch.s" -o "bin/ch$arm" "${link[@]}"
done
sha256sum bin/ch{base,strict}
sha256sum -c data/chron.sha
```

For the design-specific counts use the same labeling check on the **matched** pad-zero source for both the ordinary and independent builds. The earlier label files are still used for the base. The last two generated files are available for comparison with the [site counts](data/nsites) and [instrumented compiler and map hashes](data/variants.sha).

```bash
export LD_LIBRARY_PATH="$PWD/zydis/usr/lib/x86_64-linux-gnu"
for side in ${TRACE_ARMS:-folio sleeve ledger words feed packet stripe defer plane relay ordinal frames descent quotient rank circuit guard drawer region catalog pending atlas hinge weave berth}; do
    for arm in "$side" "st$side"; do
        prog=$arm-0
        source=matched/$prog.s
        tmp=dyna/$prog
        bin/dynamic "$source" "$tmp.lab.s"
        clang "${zen[@]}" -Wno-unused-command-line-argument "asm/$arm-pad0.o" "$tmp.lab.s" -o "$tmp.lbl" "${link[@]}"
        objcopy -j .text -O binary "pads/$prog" "$tmp.main"
        objcopy -j .text -O binary "$tmp.lbl" "$tmp.bytes"
        cmp "$tmp.main" "$tmp.bytes"
        bin/dynamic "$source" "$tmp.tr.s" "$tmp.lbl" "$tmp.map" 2>"$tmp.labels"
        sort -u "$tmp.labels" >"data/widths-$arm.tsv"
        clang "${zen[@]}" -Wno-unused-command-line-argument "asm/$arm-pad0.o" "$tmp.tr.s" -o "bin/dy$arm" "${link[@]}"
        sha256sum "$tmp.map" "bin/dy$arm"
    done
done
```

```bash
for side in folio sleeve ledger words feed packet stripe defer plane relay ordinal frames descent quotient rank circuit guard drawer; do
    for arm in "$side" "st$side"; do
        awk -v a="$arm" '$1=="sites"{print a "\t" $2}' dyna/$arm-0.labels
        sha256sum dyna/$arm-0.map bin/dy"$arm" >&3
    done
done >data/nsites 3>data/variants.sha
```

```bash
for side in region; do
    for arm in "$side" "st$side"; do
        awk -v a="$arm" '$1=="sites"{print a "\t" $2}' dyna/$arm-0.labels
        sha256sum dyna/$arm-0.map bin/dy"$arm" >&3
    done
done >data/region.sites 3>data/region.sha
for side in catalog pending; do
    for arm in "$side" "st$side"; do
        awk -v a="$arm" '$1=="sites"{print a "\t" $2}' dyna/$arm-0.labels
        sha256sum dyna/$arm-0.map bin/dy"$arm" >&3
    done
done >data/definitions.sites 3>data/definitions.sha
for side in atlas hinge weave; do
    for arm in "$side" "st$side"; do
        awk -v a="$arm" '$1=="sites"{print a "\t" $2}' dyna/$arm-0.labels
        sha256sum dyna/$arm-0.map bin/dy"$arm" >&3
    done
done >data/symbolspace.sites 3>data/symbolspace.sha
for side in berth; do
    for arm in "$side" "st$side"; do
        awk -v a="$arm" '$1=="sites"{print a "\t" $2}' dyna/$arm-0.labels
        sha256sum dyna/$arm-0.map bin/dy"$arm" >&3
    done
done >data/runtime.sites 3>data/runtime.sha
```

## Rebuild checks

I extracted the pinned source independently and reapplied the diffs in a second directory. The [release hashes](data/rebuilt.sha) cover both drivers and matched placements. The labeled and instrumented versions have separate manifests. Verify them against an unmodified copy of the record, here named `../original`. The padding recipes use `base` and `strict` as the controls. Developer-only exploratory executables are excluded.

```bash
sha256sum -c ../original/data/rebuilt.sha
sha256sum -c ../original/data/{dyna,variants,region,definitions,symbolspace,runtime}.sha
cmp data/nsites ../original/data/nsites
cmp data/region.sites ../original/data/region.sites
cmp data/definitions.sites ../original/data/definitions.sites
cmp data/symbolspace.sites ../original/data/symbolspace.sites
cmp data/runtime.sites ../original/data/runtime.sites
```

[ANALYSIS.md](ANALYSIS.md) reconstructs the numerical results from the data.

## Lower-work calibration binaries

These deliberately do less work. They must **never** be ranked as compilers. Use only in an empty private output directory on tmpfs with the commands in [commands](commands). Some of these programs overwrite the output files that the preceding compiler invocation created.

```bash
n=0
for name in nothing sources replace rewrite skim seek; do
    clang -DBUSTER_IO_KIND=$n -O3 -ffreestanding -fno-stack-protector -fno-pie -nostdlib -static -Werror -Wall -Wextra lab/calibrate.c -o "bin/$name"
    n=$((n+1))
done
clang -DBUSTER_IO_KIND=0 -O3 -ffreestanding -fno-stack-protector -fno-pie -nostdlib -static -Wl,--build-id=none -Wl,-T,lab/nano.ld lab/calibrate.c -o bin/nano
strip -s bin/nano
n=0
for name in exit readat touchat fullat freshat closeat; do
    opts=()
    if test "$n" = 0; then opts=(-Wl,-T,lab/nano.ld); fi
    clang -std=gnu11 -O3 -march=x86-64-v4 -DBUSTER_IO_KIND=$n -nostdlib -ffreestanding -fno-stack-protector -fno-pie -fuse-ld=lld -static -Wl,--build-id=none "${opts[@]}" lab/directory.c -o bin/"$name"
    strip --strip-section-headers bin/"$name"
    n=$((n+1))
done
n=0
for name in justopen grain grainexit oneread readexit onenew; do
    clang -std=gnu11 -O3 -march=x86-64-v4 -DBUSTER_MINIO=$n -nostdlib -ffreestanding -fno-stack-protector -fno-pie -fuse-ld=lld -static -Wl,--build-id=none -Wl,-T,lab/nano.ld -Wall -Wextra -Werror lab/least.c -o bin/"$name"
    strip --strip-section-headers bin/"$name"
    sha256sum bin/"$name"
    n=$((n+1))
done
```

## Running a measurement

Build off the shared host. Transfer only the required tools, linked programs, input tree without Git metadata and requested hash manifests to a new private work directory. Check both ends of each transfer with SHA-256. The saved commands refer to `bin`, `pads`, `wavefront-inputs`, `lab`, `data` and the working directory. Keep the same path for both arms. Replace the owner, title and issue link with your own current claim in the lock wrapper. Keep the timeout, affinity, CPU checks and before/after load receipts. Run one hold at a time and give the other users of the machine a turn. Never set the lock indicator manually.

The commands contain the timed invocations. On reproduction, allow absolute input paths, timestamps and installed header versions to change object digests between campaigns. Within a comparison the two arms must agree on every output. The optional independent foil in `observations.cmd` uses the environment’s pre-existing TinyCC 0.9.28rc (HEAD at `0fb54300`, 2026-09-04, Linux x86-64) binary and support headers. Place identical files at the paths in [data/tcc.sha](data/tcc.sha), with the driver named `bin/tcc` and headers under `tcc/include`. The separate foil is the final command group and may be left out if those exact inputs are unavailable. It has no bearing on the paired ratios or projections.
