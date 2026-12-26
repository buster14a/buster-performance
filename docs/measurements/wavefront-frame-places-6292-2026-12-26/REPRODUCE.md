# Reproducing the frame address measurements

For `a96b69af5` and the shared-dispatch check, see [the revised instructions](revised/REPRODUCE.md). This page describes the original comparison through `3cd53fd8f`.

The code is in [buster](https://github.com/buster14a/buster). The base was `f7c7ae062df2dae6f00dfeb1e7bdd1b482c7a701`, and the measured compiler was `1d9555d616663932b92af2544d2ceb1e0c1d0ed4`. Changes after this measured head through `3cd53fd8f` only affect tests and the optimizer guide. Builds used buster's pinned Clang 23.1.4 on Debian 13. See [the build log](checks/common), [binary and input hashes](checks/hashes) and the [placement checks](checks/sweep-build.log).

## Cold compiles

Use the [sweep instructions](https://github.com/buster14a/buster/blob/1d9555d616663932b92af2544d2ceb1e0c1d0ed4/docs/commands/wavefront-timing.md) with the pinned Wavefront inputs. Run from buster at the measured revision. Supply the session owner, title and link for the shared host.

```bash
mkdir -p build
clang -O2 tools/ci/fetch-pinned.c -o build/fetch-pinned
build/fetch-pinned wavefront /tmp/wf-inputs
clang -O2 tools/wavefront/wf_bench.c -o build/wf_bench -lm
export BUSTER_SWEEP_DRIVER=buster-wf-opt
export BUSTER_SWEEP_BASE=f7c7ae062df2dae6f00dfeb1e7bdd1b482c7a701
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
build/wf_bench --sweep build build/sweep-6292 /tmp/wf-inputs
build/wf_bench --sweep send build/sweep-6292 "$OWNER" "$TITLE" "$LINK"
build/wf_bench --sweep report build/sweep-6292
```

The official report checks the receipts and recomputes early stopping bounds. For absolute times, [cold.c](kit/cold.c) uses the recorded round counts and averages the after-itself medians across the two labels of each build and all their copies. Repeated cells use the second run. The old handoff had its own base and head. Its completed samples were retrieved separately with the saved manifest. The timing logs retain the sweep's timing lines and omit the machine queue's unrelated commands.
Trailing spaces were stripped from disassembly and check logs. The runtime logs omit process lists and other users’ lock details. The raw sample files and TSVs are unchanged.

Run the summaries offline from this record.

```bash
clang -std=c17 -O2 kit/cold.c -o /tmp/cold -lm
for s in m5 sweep-6292; do
    /tmp/cold "sweep/$s/raw" >"/tmp/$s.cold.tsv" 2>"/tmp/$s.pads.tsv"
    cmp "/tmp/$s.cold.tsv" "data/$s.cold.tsv"
    cmp "/tmp/$s.pads.tsv" "data/$s.pads.tsv"
done
clang -std=c17 -O2 kit/whole-report.c -o /tmp/whole-report -lm
cat data/whole-frame-*.tsv | /tmp/whole-report /tmp/frame base head
clang -std=c17 -O2 kit/guard.c -o /tmp/guard -lm
cat data/guard-*.tsv | /tmp/guard >/tmp/guard.tsv
clang -std=c17 -O2 kit/frame-extra.c -o /tmp/frame-extra -lm
cat data/extra-{1,8,40}.tsv | /tmp/frame-extra >/tmp/extra.tsv 2>/tmp/extra.layouts.tsv
```

The `-O0` driver has identical objects. In buster, with `build/flags` from `BUSTER_HOST_ARCH=vector ./build.sh print-host-flags` (NUL-separated), compare as follows.

```bash
set -euo pipefail
mapfile -d '' -t arch <build/flags
for arm in base head; do
    (cd build/sweep-6292/src-$arm
    read -r -a flags <<< "$(sed -n 's/^buster-wf-cc compile //p' tools/wavefront/drivers.flags)"
    clang "${arch[@]}" "${flags[@]}" -Isrc -c tools/wavefront/wf_cc.c -o ../$arm.wf_cc.o)
done
sha256sum build/sweep-6292/*.wf_cc.o
cmp build/sweep-6292/{base,head}.wf_cc.o
```

## Building the programs

Keep buster, buster-performance and an empty working directory beside one another. Put the pinned toolchain first on PATH. The kit is adapted from [the branch comparison](../wavefront-opt-6075-branch-exits-2026-12-26/kit) and [the handoff](../wavefront-opt-5520-handoff-2026-12-26/kit) at buster-performance `a35344c9fce55ea482b276db222bf366d8700f44`. The latter supplied the C probe and report readers. The COFF inputs use the [existing generator](../wavefront-inline-programs-6090-2026-12-24/scripts/coff-objects.py). The kit expects the RAD development headers, including X11, GL, EGL, FreeType and PNG, under `apt/root/usr/include`. This run unpacked the Debian packages there. For matching the hashes of files with debug paths, the working directory here was `/workspace/wfwork`.

```bash
set -euo pipefail
export W=$PWD
R=../buster-performance/docs/measurements/wavefront-frame-places-6292-2026-12-26
cp -a "$R/kit" .
chmod +x kit/{campaign,common,lock,runner,whole,build}
mkdir -p logs data obj
ln -s /tmp/wf-inputs inputs
cp -r ../buster/tests/wavefront/{opt_bench,lua} .
curl -fLsS https://raw.githubusercontent.com/sqlite/sqlite/version-3.53.2/test/speedtest1.c -o speedtest1.c
curl -fLsS https://zlib.net/fossils/zlib-1.3.1.tar.gz -o zl.tar.gz
curl -fLsS https://sourceware.org/pub/bzip2/bzip2-1.0.8.tar.gz -o bz.tar.gz
grep -E '  (speedtest1.c|zl.tar.gz|bz.tar.gz)$' "$R/checks/common" | sha256sum -c -
tar -xzf zl.tar.gz
tar -xzf bz.tar.gz
kit/common >logs/common 2>&1
clang -std=c17 -O2 kit/watch.c -o watch -lm
set -euo pipefail
mkdir -p probe
for arm in base head; do cp ../buster/build/sweep-6292/$arm/p0/buster-wf-cc "$arm.opt"; done
for arm in clang base head; do
    if [[ $arm = clang ]]; then driver=(clang); else driver=(./$arm.opt --opt-strict --opt-verify -isystem "$(clang -print-resource-dir)/include"); fi
    "${driver[@]}" -c -O2 -std=gnu17 -fno-pie -ffp-contract=off -march=x86-64-v3 kit/frame.c -o "probe/$arm.o"
    clang -no-pie "probe/$arm.o" -o "probe/$arm"
    "probe/$arm" > "probe/$arm.output"
    cmp probe/clang.output "probe/$arm.output"
    size "probe/$arm.o"
    objdump -dr --disassemble=run64 "probe/$arm.o" >"probe/$arm.run64"
    grep -Ec 'lea.*\(%rbp' "probe/$arm.run64" || true
done
sha256sum probe/*.output
tail -1 probe/head.output

set -euo pipefail
for a in base head clang2; do
    echo "$a"
    kit/build "$a" st lua bz zl rad link >"logs/$a.build" 2>"logs/$a.build.err" || { tail -10 "logs/$a.build.err"; exit 1; }
    awk -F'\t' '$3==0{print $1,$2,$3,$4}' "logs/$a.build"
done

set -euo pipefail
clang -std=c17 -O2 -Wall -Wextra -Werror kit/static-count.c -o static-count
printf 'arm\tunit\tinstructions\tlea\tframe_lea\tnext_lea\tnext_mov\tframe_mov\n' >data/static.tsv
for unit in link rad sqlite3 lua_lvm; do
    for a in base head; do
        objdump -dw --no-show-raw-insn "obj/$a/$unit.o" | ./static-count "$a" "$unit" >>data/static.tsv
    done
done
cat data/static.tsv
```

The static counts read every disassembled instruction in the four objects. `frame_lea` counts exactly `lea disp(%rbp),reg`. The next two columns count its immediate use by another LEA or by a MOV or VMOV through that register with no index. `frame_mov` counts MOV and VMOV with a base of RBP and no index. The adjacent pairs are a subset of the straight-line opportunities in the issue.

For the additional Lua layouts, keep the same objects and continue the rotation, order reversal and padding series that [build](kit/build) uses.

```bash
set -euo pipefail
export LC_ALL=C
: >logs/lua.extra
for ((k=8;k<72;k++)); do
    p=$((k*528))
    clang -DWF_PAD_BYTES=$p -c ../buster/tools/wavefront/wf_pad.c -o common/pad$p.o
    for a in base head; do
        objs=(obj/$a/lua_*.o)
        count=${#objs[@]}
        order=()
        for ((i=0;i<count;i++)); do order+=("${objs[$(((k*7+(k%2?count-1-i:i))%count))]}"); done
        f=bin/$a.lua.$k
        clang -no-pie common/pad$p.o "${order[@]}" -o "$f" -lm -ldl -lpthread -lrt
        sha256sum "$f" >>logs/lua.extra
    done
done
tar -czf extra.tgz $(cut -c67- logs/lua.extra) logs/lua.extra
sha256sum extra.tgz
```

## Timing the programs

Copy `kit`, `watch`, `bin`, `common`, `coff` and `lua` to a new directory on benchpress. Use a fresh owner in [lock](kit/lock) and supply the session's title and link. Each lock request pins one comparison to CPU 2 and times out after 114 s. The recorded comparisons used these commands, with one lock per group of layouts.

```bash
mkdir -p logs data
kit/campaign 'base head' frame '0 2 4 6' '1 3 5 7'
set -e; for p in 0 3 6; do kit/lock guard-$p kit/whole guard-$p "base head" "$p" 25 st arithmetic calls closures strings tables rad; done
set -e; for range in 1 8 40; do rounds=4; layouts=$(seq "$range" "$((range+31))"|paste -sd" "); if [[ $range == 1 ]]; then layouts=1; rounds=16; fi; kit/lock "extra-$range" kit/whole "extra-$range" "base head" "$layouts" "$rounds" calls closures strings tables arithmetic; done
```

[whole](kit/whole) gets fresh answers from the Clang build before each comparison. Each sample is a fresh process. Its answer has to match before [watch](kit/watch.c)'s numbers enter the TSV. The first four fields identify the arm, workload, layout and round. The rest are wall nanoseconds, resource usage and the four user-mode counters with their enabled and running times. The three guard placements and additional Lua checks use the same executables as the main comparison wherever the layouts overlap.

## Compiler checks

At the final revision of the branch, use the same staged tools and the Wavefront input directory. The [Wavefront guide](https://github.com/buster14a/buster/blob/3cd53fd8ffbca87c61d1c17ecfd321ac1e63eb38/docs/commands/wavefront.md) lists the Debian development headers and other requirements. This host used an overlay of those headers, QEMU, Csmith 2.3.0 and the Clang 23 resource directory. The logs show the exact gate selections, including a retry of the remaining gates after the fixture change.

```bash
clang -O2 tools/wavefront/wf_gates.c -o build/wf_gates -lm
args=(--arch vector --inputs /tmp/wf-inputs --repo "$PWD" --clang "$(command -v clang)" --rad-system-headers --require-qemu)
build/wf_gates "${args[@]}"
build/wf_gates "${args[@]}" --only msan,equiv
build/wf_gates "${args[@]}" --only tsan,csmith,number,gen
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
clang -std=c17 -O3 "${arch[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront tools/wavefront/wf_opt_b2_test.c -o build/wf_opt_b2_test -lm
build/wf_opt_b2_test --exec --every-fault
```

For YARPGen, follow the [differential testing guide](https://github.com/buster14a/buster/blob/3cd53fd8ffbca87c61d1c17ecfd321ac1e63eb38/docs/commands/wavefront-optimizer.md#differential-runs-wf_opt_diff-5524). Use YARPGen at `1adb290f453505838f3aa33dc571f292b0c1810f` built in Release with g++ 14, the release `wf_opt_diff`, `buster-wf-cc` and `wf_objcheck` from the default gate and the head's p0 optimizer.

```bash
build/wf_opt_diff yarpgen --seeds 1..1400 --known tests/wavefront/opt_exec/yarpgen_known.tsv \
    --yarpgen "$W/yp/build/yarpgen" --wf-cc build/buster-wf-cc --wf-opt "$W/head.opt" \
    --objcheck build/wf_objcheck --clang "$(command -v clang)" --jobs 2
```

## Lua placement diagnostics

The additional-layout binaries use the hash list in [lua.extra](checks/lua.extra). The address table is from GNU nm on the same binaries. To see the grouping by function addresses, run from the working directory after collecting the raw data and computing `data/extra.layouts.tsv`.

```bash
for a in base head; do
    for k in {0..71}; do
        nm -S bin/$a.lua.$k | awk -v a=$a -v p=$k '$4=="luaV_execute"||$4=="luaD_precall"||$4=="luaD_poscall"{print a,p,$4,$1,$2}'
    done
done > data/lua.addresses
clang -std=c17 -O2 kit/addresses.c -o addresses -lm
./addresses < data/lua.addresses > data/positions.tsv
```

For the follow-up, hold the object order from layout 1 fixed and adjust the initial pad to put `luaV_execute` at each of four addresses in both arms. These are new layouts, separate from the three runtime checks. Only the function entry is matched. Instruction offsets inside the function and the addresses of other functions can still differ.

```bash
set -euo pipefail
export LC_ALL=C
: >logs/lua.control
for a in base head; do
    objs=(obj/$a/lua_*.o)
    count=${#objs[@]}
    order=()
    for ((i=0;i<count;i++)); do order+=("${objs[$(((7+count-1-i)%count))]}"); done
    addr=$(nm bin/$a.lua.1 |awk '$3=="luaV_execute"{print $1}')
    for k in {72..75}; do
        pad=$((528+0x412000+16*(k-72)-16#$addr))
        clang -DWF_PAD_BYTES=$pad -c ../buster/tools/wavefront/wf_pad.c -o common/pad$pad.o
        f=bin/$a.lua.$k
        clang -no-pie common/pad$pad.o "${order[@]}" -o "$f" -lm -ldl -lpthread -lrt
        entry=$(nm "$f" |awk '$3=="luaV_execute"{print $1}')
        ((16#$entry==0x412000+16*(k-72)))
        echo "$a $k $pad $entry $(sha256sum "$f")" >>logs/lua.control
    done
done
cat logs/lua.control
tar -czf control.tgz bin/{base,head}.lua.7{2,3,4,5}
sha256sum control.tgz
```

Copy the eight binaries to the run directory on the 9700X, run the following command and retrieve `data/control.tsv`.

```bash
kit/lock control kit/whole control "base head" "72 73 74 75" 25 calls closures tables
```

The same `guard.c` reader takes the argument `control` for this comparison.

```bash
/tmp/guard control < data/control.tsv > /tmp/control.medians.tsv
cmp /tmp/control.medians.tsv data/control.medians.tsv
```

The three missing seeds used [diff-one](kit/diff-one) on the build host. For each, the known file contains only its own rows. [yp-limits](kit/yp-limits) directly checks the refusal on both large programs. [ypcheck](kit/ypcheck) uses the unmodified harness and a known file restricted to the interval on benchpress, with the same tools and optimizer binaries transferred from the build host. The scripts use the shell variable `W` for the working directory. Here `localgate` provides the development headers and Csmith by read-only mount. On a host with those installed, it can simply execute its arguments.

```bash
# From buster, with the three tools in $W/wf-opt-diff-tools.
"$W/kit/diff-one" head 86 108 409
cp tests/wavefront/opt_exec/yarpgen_known.tsv "$W"
cd "$W"
kit/yp-limits head
# After transferring kit, wf-opt-diff-tools, head.opt, yp/build/yarpgen and yarpgen_known.tsv.
kit/lock ypcheck kit/ypcheck head
```
