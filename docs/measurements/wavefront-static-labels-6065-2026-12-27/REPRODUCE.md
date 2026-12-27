## Reproducing the integrated measurements

Use Debian 13 with Buster's Clang 23.1.4 and the [pinned Wavefront inputs](https://github.com/buster14a/buster/blob/8347a33c338bb8c4175055fc5f51eacc093f9fd4/docs/commands/wavefront.md#wf_gates). The build machine was a Cloud EPYC VM. All wall time comparisons below use CPU 2 of the Ryzen 7 9700X under `exclusive.sh`.

### Cold compiler

Use the [sweep commands and file checks](https://github.com/buster14a/buster/blob/8347a33c338bb8c4175055fc5f51eacc093f9fd4/docs/commands/wavefront-timing.md) with the driver, base and corpus list below. The [manifest](sweep/manifest) identifies all inputs and binaries. The [report](sweep/report.md) gives the per-placement ratios, controls, stopping rules and retests for the [raw samples](sweep/raw/). In the sweep directory the optimizer is installed under the executable name `buster-wf-cc`.

```bash
export BUSTER_SWEEP_DRIVER=buster-wf-opt
export BUSTER_SWEEP_BASE=9dbbb6926afef8fee1567daf70ce0c28afa4497a
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
clang -O2 tools/wavefront/wf_bench.c -o build/wf_bench -lm
build/wf_bench --sweep build build/sweep6539c "$WFI"
build/wf_bench --sweep send build/sweep6539c "$OWNER" "$TITLE" https://github.com/buster14a/buster/pull/6539
build/wf_bench --sweep report build/sweep6539c
```

For the [unoptimized object comparison](checks/o0-c.log), compile `tools/wavefront/wf_cc.c` in the base tree with `-Isrc`, the NUL-separated flags from `BUSTER_HOST_ARCH=vector ./build.sh print-host-flags` and the `buster-wf-cc compile` line from `tools/wavefront/drivers.flags`. Compare that object with the head's `wf_cc.o` from `wf_gates --arch vector --keep-tmp` using `cmp`.

### Programs

Use the [frame-address kit and instructions](https://github.com/buster14a/buster-performance/tree/270d6581ed09399dec2d95cb1f6dce6b058ab86a/docs/measurements/wavefront-frame-places-6292-2026-12-26) through the program builds and timing steps. Replace the two optimizer binaries with each side's placement 0 build from the sweep. The shared input and padding commands, compiler switches, link orders, Clang reference, guard and measurements are unchanged. Adjust the two paths to wf_pad.c and the COFF input generator for your checkout and use your own lock attribution. The [program manifest](runtime/manifest) includes the executables and inputs. Debug information contains build paths. [Code hashes](runtime/text-hashes) cover the linked `.text` bytes alone.

The six programs use eight layouts with different padding, object order or both. `kit/whole` alternates the order of the two arms and checks each result against Clang before retaining its counters. Each `kit/lock` call has a separate hold with a 114-second timeout. The [#5520](https://github.com/buster14a/buster/issues/5520) guard uses 25 pairs at each of layouts 0, 3 and 6. The wider study uses four pairs at each of eight layouts.

```bash
for p in 0 3 6; do
    kit/lock guard-$p kit/whole guard-$p "base head" "$p" 25 st arithmetic calls closures strings tables rad
done
kit/campaign 'base head' labels '0 2 4 6' '1 3 5 7'
clang -std=c17 -O2 kit/guard.c -o guard -lm
clang -std=c17 -O2 kit/whole-report.c -o whole-report -lm
cat data/guard-{0,3,6}.tsv | ./guard > data/summary.tsv
cat data/whole-labels-{0246,1357}.tsv | ./whole-report data/eight base head
```

### Lua arithmetic

Two of three readings crossed 1.02. On the 9700X use eight new files per arm at each of the same three placements, keeping the instructions and absolute addresses unchanged. Alternate the order within each pair of files and let the kit rotate and reverse it by round. Each file has 25 timed runs. Report the ratio of the two means of eight medians and, separately, the ratio of pooled medians.

```bash
set -eu
arms=""
for n in 1 2 3 4 5 6 7 8; do
    for p in 0 3 6; do
        for a in base head; do
            cp --reflink=never bin/$a.lua.$p bin/$a$n.lua.$p
            cmp bin/$a.lua.$p bin/$a$n.lua.$p
        done
    done
    if test $((n % 2)) = 1; then arms="$arms base$n head$n"; else arms="$arms head$n base$n"; fi
done
for arm in $arms; do sha256sum bin/$arm.lua.0 bin/$arm.lua.3 bin/$arm.lua.6; done >data/arith-hashes.tsv
kit/lock copies kit/whole copies "$arms" "0 3 6" 25 arithmetic
LC_ALL=C sort -k3,3n -k1,1 -k5,5n data/copies.tsv | awk '
BEGIN { print "layout\tcopy\tbase_ms\thead_ms\tratio" }
{ if ($2!="arithmetic" || $3!~/^(0|3|6)$/ || $1!~/^(base|head)[1-8]$/ || $4<0 || $4>24 || seen[$1,$3,$4]++) exit 1 }
++n[$1,$3]==13 { i=substr($1,5); if($1~/^base/) x[$3,i]=$5/1e6; else printf "%d\t%d\t%.6f\t%.6f\t%.8f\n",$3,i,x[$3,i],$5/1e6,$5/1e6/x[$3,i] }
END { if(NR!=1200) exit 1 }' >data/copies.summary.tsv
awk 'NR>1 { n[$1]++; a[$1]+=$3; b[$1]+=$4; if ($5>1.02) over[$1]++ }
END {for(k in n) print k,n[k],a[k]/n[k],b[k]/n[k],b[k]/a[k],over[k]+0}' data/copies.summary.tsv
LC_ALL=C sort -k3,3n -k1.1,1.1 -k5,5n data/copies.tsv | awk 'NR%200==100{x=$5} NR%200==101{u=($5+x)/2e6; if ($1~/^base/) a=u; else print $3,a,u,u/a}'
```

For another 64 layouts continue the same padding, object rotation and reversal series. Also build two controls for each original layout, changing only the pad. The dispatch jump in the head is 1,135 bytes earlier. Move it forward 1,136 bytes or move the base's back 1,136 bytes. At layout 0 add 4 KiB to avoid a negative pad. This brings the low 12 bits of the two jump addresses within one byte. See [the disassembly](runtime/dispatch) and [file hashes](runtime/lua.extra). The controls measure how sensitive the program is to moving its code. Other instructions also move.

```bash
set -euo pipefail
export LC_ALL=C
: >logs/lua.extra
for k in {8..71} 0 3 6; do
    for a in base head; do
        p=$((k*528))
        arm=$a
        if ((k<8)); then
            arm=${a}shift
            if [[ $a = head ]]; then p=$((p+1136)); else p=$((p-1136)); if ((p<0)); then p=$((p+4096)); fi; fi
        fi
        clang -DWF_PAD_BYTES=$p -c /workspace/buster/tools/wavefront/wf_pad.c -o common/extra$p.o
        objs=(obj/$a/lua_*.o)
        count=${#objs[@]}
        order=()
        for ((i=0;i<count;i++)); do order+=("${objs[$(((k*7+(k%2?count-1-i:i))%count))]}"); done
        f=bin/$arm.lua.$k
        clang -no-pie common/extra$p.o "${order[@]}" -o "$f" -lm -ldl -lpthread -lrt
        sha256sum "$f" >>logs/lua.extra
    done
done
for k in 0 3 6; do
    for arm in base headshift baseshift head; do
        echo "$arm $k $(objdump -d --disassemble=luaV_execute bin/$arm.lua.$k | grep -E 'jmp +\*')"
    done
done |tee logs/dispatch
tar -czf extra.tgz $(cut -c67- logs/lua.extra) logs/lua.extra
```

Copy the archive to the same working directory on benchpress, unpack and run the following. Return the TSVs and summarize each layout by its median per arm. The extra layouts have four rounds each. The shift test has 25. For the 64 layouts report the geometric mean of paired ratios and the standard error of their logarithms.

```bash
set -e
sha256sum --quiet -c logs/lua.extra
kit/lock extra kit/whole extra "base head" "$(seq 8 71|paste -sd' ')" 4 arithmetic
kit/lock shift kit/whole shift "base head baseshift headshift" "0 3 6" 25 arithmetic
LC_ALL=C sort -k3,3n -k1,1 -k5,5n data/extra.tsv | awk '
BEGIN { print "layout\tbase_ms\thead_ms\tratio" }
{ if ($2!="arithmetic" || $3<8 || $3>71 || $1!~/^(base|head)$/ || $4<0 || $4>3 || seen[$1,$3,$4]++) exit 1 }
++n[$1,$3]==2 { v=$5 }
n[$1,$3]==3 { m=($5+v)/2e6; if ($1=="base") a=m; else printf "%d\t%.7f\t%.7f\t%.8f\n",$3,a,m,m/a }
END { if(NR!=512) exit 1 }' > data/extra.summary.tsv
awk 'NR>1 {s+=log($4); ss+=log($4)^2; n++; a+=$2; b+=$3; if ($4>1.02) over++; if ($4<0.98) under++}
END {print n, a/n,b/n,b/a,exp(s/n),sqrt((ss-s*s/n)/(n-1)/n),over+0,under+0}' data/extra.summary.tsv
LC_ALL=C sort -k3,3n -k1,1 -k5,5n data/shift.tsv | awk '
BEGIN { print "layout\tbase_ms\thead_ms\tbase_shift_ms\thead_shift_ms\thead/base\thead_shift/base\thead/base_shift\tbase_shift/base" }
{ if ($2!="arithmetic" || $3!~/^(0|3|6)$/ || $1!~/^(base|head)(shift)?$/ || $4<0 || $4>24 || seen[$1,$3,$4]++) exit 1 }
++n[$1,$3]==13 { t[$1]=$5/1e6; if ($1=="headshift") printf "%d\t%.6f\t%.6f\t%.6f\t%.6f\t%.8f\t%.8f\t%.8f\t%.8f\n",$3,t["base"],t["head"],t["baseshift"],t["headshift"],t["head"]/t["base"],t["headshift"]/t["base"],t["head"]/t["baseshift"],t["baseshift"]/t["base"] }
END { if(NR!=300) exit 1 }' >data/shift.summary.tsv
cat data/shift.summary.tsv
```

The eight-layout measurement with four pairs gave a larger effect than the 64 layouts. For a separate confirmation at the same sample count as the original guard, use 25 pairs in every one of the 64 additional layouts. Keep these observations separate from the four-pair comparison.

```bash
set -e
for n in 8 40; do
    kit/lock "arith-$n" kit/whole "arith-$n" "base head" "$(seq "$n" "$((n+31))"|paste -sd' ')" 25 arithmetic
done
cat data/arith-{8,40}.tsv | LC_ALL=C sort -k3,3n -k1,1 -k5,5n | awk '
BEGIN { print "layout\tbase_ms\thead_ms\tratio" }
{ if ($2!="arithmetic" || $3<8 || $3>71 || $1!~/^(base|head)$/ || $4<0 || $4>24 || seen[$1,$3,$4]++) exit 1 }
++n[$1,$3]==13 { m=$5/1e6; if ($1=="base") a=m; else printf "%d\t%.6f\t%.6f\t%.8f\n",$3,a,m,m/a }
END { if(NR!=3200) exit 1 }' > data/wide.summary.tsv
awk 'NR>1 {s+=log($4); ss+=log($4)^2; n++; a+=$2; b+=$3; if ($4>1.02) over++; if ($4<0.98) under++}
END {print n, a/n,b/n,b/a,exp(s/n),sqrt((ss-s*s/n)/(n-1)/n),over+0,under+0}' data/wide.summary.tsv
```

### Correctness

Use the staged Clang and input directory above from the head checkout. Run `build/wf_gates --arch vector --inputs "$WFI" --keep-tmp` and use the binaries in its temporary directory. For the final three gates in this VM the local copy of the runner used 360 seconds for the one call to `wf_run_proc(av_ex, ...)` for the sanitized B2 test. The test binary, options and inputs were unchanged. The repository and CI retained the 120 second limit.

For each of [the five programs](https://github.com/buster14a/buster/issues/6065), [more.c](checks/more.c) and [aliases.c](checks/aliases.c), build with `buster-wf-opt -O2 --opt-verify --opt-strict --opt-list -c`. Link each object with Clang once with `-pie` and once with `-no-pie`, and compare stdout to the Clang program. Also link the optimized `tests/wavefront/values/label_table.c` with its `label_table_main.c` in the same directory. Run [joins.c](checks/joins.c) at O1 through O3. For [fallback.c](checks/fallback.c) use `--opt-report` in place of strict mode and check a zero exit status.

For the generated tests use the [differential testing guide](https://github.com/buster14a/buster/blob/8347a33c338bb8c4175055fc5f51eacc093f9fd4/docs/commands/wavefront-optimizer.md#differential-runs-wf_opt_diff-5524) with `wf_opt_diff`, `buster-wf-cc`, `buster-wf-opt` and `wf_objcheck` from the gates. Use Csmith seeds 1 through 160 and YARPGen at `1adb290f453505838f3aa33dc571f292b0c1810f` with seeds 1 through 1,400. The lists of known results live in `tests/wavefront/opt_exec/{csmith,yarpgen}_known.tsv`.

Use the frame-address kit's `yp-limits` with the head's two Wavefront drivers and the same generator to check seeds 86 and 108 directly. For the differential retries, in a temporary copy of `wf_opt_diff.c` set `diff_yarpgen_limits` to `{ 60u, 120u, 20u }`. This extends only Clang's two execution limits. Use `--jobs 1` and `--seeds 86..87` or `--seeds 108..109` with the rows for the corresponding range in the known list. Each range includes an accepted program because the harness requires at least one correct O2 result.

### Comparing the revision with the integrated head

Build the original sweep at `8347a33c3` in a separate directory and repeat at the revised head. Change only the driver in the frame-address kit, using the same build paths for source files, switches and link orders. The build name `final` uses the revised optimizer. Compare all 61 objects and 48 linked files against `head` with `cmp`. For the linker only, compare again after substituting the original build time at `lnk_config.c`'s `__TIME__`. The [checksums and byte differences](runtime/final-comparison) use SHA-256 of the unmodified files and the one-based position and octal values from `cmp -l`. No modified files were timed.

The archived reports for the integrated and revised pair use the [report reader from #6549](https://github.com/buster14a/buster/commit/ff8e308d79b14016086145892ec0d10025268099) on the same samples. It prints the head commit and tree on the machine-readable line that the original tool left empty. Compare each report with the output from the original reader and check both evidence lines against the two lines in `revisions`.

For the revised head's [combined dispatch check](checks/dense.c), compile with `buster-wf-opt -O2 --opt-strict --opt-verify --opt-list -c dense.c -o dense2.o`, then use `readelf -rW dense2.o` and `objdump -d --disassemble=dispatch dense2.o`. Link and run with Clang as in the five-program comparison above. Repeat at O1 and O3.

For the revised YARPGen check use the same generator and longer Clang limits above in four 350-seed batches starting at 1, 351, 701 and 1051. Use four jobs and pass the rows in the corresponding seed range from the known list to each batch.
