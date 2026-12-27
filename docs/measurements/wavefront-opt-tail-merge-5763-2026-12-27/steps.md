# Reproduce the census and object comparison

The code in `kit/` is a measurement fixture. Build outside the compiler checkout. Commands below are Bash, starting at the root of [Buster at efa06771c](https://github.com/buster14a/buster/tree/efa06771c645c3a8c8e7e46de0f3f26d1d9bf397). Set `R` to the absolute path of this record in a full buster-performance checkout. Set `W` to an empty scratch directory and export it. Keep the same shell through these sections.

## Inputs and revisions

I used the repository's Clang 23.1.4, host flags for the 9700X, Linux x86-64, a Debian 13 build host and its RAD system headers. Use [the compiler guide](https://github.com/buster14a/buster/blob/efa06771c645c3a8c8e7e46de0f3f26d1d9bf397/docs/commands/wavefront.md) for the LLVM release, `fetch-pinned` and the RAD dependencies. The paths in these commands use the system's Clang resource headers and Debian multiarch paths. A different sysroot can change RAD's input. Use the same input paths for hashing. All timing comparisons used the 9700X.

The initial dump came from `488a56cc04f9db97cd13c753fcb1d5f0bc12af1f`. [The next merge](https://github.com/buster14a/buster/compare/488a56cc04f9db97cd13c753fcb1d5f0bc12af1f...efa06771c645c3a8c8e7e46de0f3f26d1d9bf397) changed first-error diagnostics. I pinned the compiler comparison to `efa06771c645c3a8c8e7e46de0f3f26d1d9bf397`. Both base builds and all three variants produced the same objects as their earlier counterparts, including the 12 linked runtime programs per variant. [best.patch](kit/best.patch) specifies the trial source, including its B2 regression, independently of local commit `1b45a1f8d910cf140386799f34f48a8f5c8bb21b`. `zero` and `wide` use [plan.patch](kit/plan.patch) and [plan.h](kit/plan.h) applied to the base.

```bash
set -euo pipefail
export LC_ALL=C W R
test "$(git rev-parse HEAD)" = efa06771c645c3a8c8e7e46de0f3f26d1d9bf397
cp -R "$R/kit" "$W/kit"
clang -O2 src/buster/tools/ci/fetch-pinned.c -o "$W/fetch-pinned"
"$W/fetch-pinned" wavefront "$W/inputs"
mkdir -p "$W"/{ir,raw,checks,inputs/raddebugger/build}
BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags > "$W/flags"
mapfile -d '' -t arch < "$W/flags"
opts=(-std=c17 -O3 "${arch[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc)
read -r -a compile < <(sed -n 's/^buster-opt compile //p' src/buster/app/drivers.flags)
read -r -a link < <(sed -n 's/^buster-opt link //p' src/buster/app/drivers.flags)
for dir in fast plan; do
    mkdir -p "$W/$dir"
    git archive HEAD src | tar xf - -C "$W/$dir"
done
patch -d "$W/fast" -p1 < "$R/kit/best.patch"
patch -d "$W/plan" -p1 < "$R/kit/plan.patch"
ln -s "$W/fast/src" "$W/short"
```

## Recount

[The old census](https://github.com/buster14a/buster-performance/blob/59c3f46de23dbc87cc343736746559345f09fe6d/docs/measurements/wavefront-opt-5681-edge-tail-call-census-2026-12-21/scripts/census_5681.c) is unchanged apart from its include paths and `wf_opt_load_bin`'s optional diagnostic buffer. `census.c` adapts that program's WFIR loader and B2 driver. The independent count uses `census.h` and `bounds.h`. Each test and compiler is a unity translation unit.

```bash
c0=$W/ir/old.c
git -C "$R" show 59c3f46de23dbc87cc343736746559345f09fe6d:docs/measurements/wavefront-opt-5681-edge-tail-call-census-2026-12-21/scripts/census_5681.c > "$c0"
sed -e 's@buster/compiler/c_wavefront_opt_b2@buster/compiler/opt/b2@g' \
    -e 's/wf_opt_load_bin(bin, len, \&mod)/wf_opt_load_bin(bin, len, \&mod, NULL, 0u)/' "$c0" > "$W/ir/c5681.c"
d=$W/ir
clang "${opts[@]}" src/tests/compiler/opt/b1.c -o "$d/wf_opt_b1_test" -lm
clang "${opts[@]}" src/tests/compiler/opt/b2.c -o "$d/wf_opt_b2_test" -lm
clang "${opts[@]}" "$d/c5681.c" -o "$d/c5681" -lm
clang "${opts[@]}" "$W/kit/census.c" -o "$d/census" -lm

two_dumps()
{
    sql=$W/inputs/corpus/sqlite
    "$d/wf_opt_b1_test" --file "$sql/sqlite3.c" --require-fn sqlite3VdbeExec --require-fn yy_reduce --min-cov 90 --dump-bin "$d/sqlite3.wfir" -w -I"$sql" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
    "$d/wf_opt_b1_test" --file "$W/inputs/lua/src/lvm.c" --require-fn luaV_execute --min-cov 90 --dump-bin "$d/lvm.wfir" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
}
two_dumps
(cd "$W/inputs/raddebugger/build"
 "$d/wf_opt_b1_test" --file ../src/raddbg/raddbg_main.c --dump-bin "$d/raddbg.wfir" --unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
sha256sum "$d"/*.wfir
for x in sqlite3 lvm raddbg; do
    "$d/wf_opt_b2_test" --dump "$d/$x.wfir" --verify
    "$d/c5681" "$d/$x.wfir" sqlite3VdbeExec yy_reduce luaV_execute rd_frame > "$W/raw/legacy-$x.log"
    "$d/census" "$d/$x.wfir" 2> "$W/raw/dump-$x.tsv"
done
```

For the three historical rows, the include paths and test drivers are the earlier ones. The old loader takes three arguments until #6103.

```bash
for r in bff2643 768a7d2e6 626b6db2c; do
    d="$W/history/$r"
    mkdir -p "$d"
    git rev-parse "$r"
    git archive "$r" src/buster tools/wavefront | tar xf - -C "$d"
    (
        cd "$d"
        flags=(-std=c17 -O2 "${arch[@]}" -fno-strict-aliasing -Wno-unused-function -Isrc -Itools/wavefront)
        clang "${flags[@]}" tools/wavefront/wf_opt_b1_test.c -o wf_opt_b1_test -lm
        if test "$r" = 626b6db2c; then
            sed 's/wf_opt_load_bin(bin, len, \&mod)/wf_opt_load_bin(bin, len, \&mod, NULL, 0u)/' "$c0" > cc.c
        else
            cp "$c0" cc.c
        fi
        clang "${flags[@]}" cc.c -o c5681 -lm
        two_dumps
        for u in sqlite3 lvm; do
            ./c5681 "$u.wfir" sqlite3VdbeExec yy_reduce luaV_execute rd_frame > "$u.txt"
        done
    )
done
```

## Production objects

Use the release drivers for sizes and comparisons. The programs that print diagnostic rows use ordinary libc startup for stdio, leaving off just the custom entry point at the end of `link`. The strict driver observation includes verification and lives after K-Emit, while B1's temporary inlined body is still available. The `--opt-verify` check only covers the stream before the experimental change. The object and execution checks are separate.

```bash
release()
(
    name=$1
    shift
    clang "${arch[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=0 "$@" -Isrc -c src/buster/app/opt.c -o "$W/$name.o"
    clang "$W/pad.o" "$W/$name.o" -o "$W/$name.opt" "${link[@]}"
)
observer()
(
    name=$1
    shift
    clang "${arch[@]}" "${compile[@]}" "$@" -Isrc src/buster/app/opt.c -o "$W/$name.opt" "${link[@]:0:3}"
)
clang -DWF_PAD_BYTES=0 -c src/buster/tools/dev/pad.c -o "$W/pad.o"
release base
release fast -I"$W/fast/src"
release zero -DBUSTER_TAIL_EXTRA=0 -I"$W/plan/src" -I"$W/kit"
release wide -DBUSTER_TAIL_EXTRA=1 -I"$W/plan/src" -I"$W/kit"
p=buster/compiler/opt
mkdir -p "$W/count/$p"
sed -e '/#include <buster\/compiler\/opt\/period.c>/a #include "census.h"' \
    -e '/wf_opt_codegen_verify_b2(cg, eng, fn, built, \&b2);/a\            count_tails(\&cg->mod, ir, \&b2, \&cg->b2.arena);' \
    "src/$p/codegen.c" > "$W/count/$p/codegen.c"
observer count -I"$W/count" -I"$W/kit"

count_objects()
(
    a=$1
    d=$W/obj/$a
    mkdir -p "$d"
    compile_unit()
    {
        local unit=$1
        shift
        "$W/$a.opt" -O2 --opt-strict --opt-verify -c "$@" -o "$d/$unit.o" 2> "$W/raw/$a-$unit.tsv"
    }
    sql=$W/inputs/corpus/sqlite
    compile_unit sqlite3 "$sql/sqlite3.c" -w -I"$sql" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
    compile_unit lvm "$W/inputs/lua/src/lvm.c" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
    cd "$W/inputs/raddebugger/build"
    compile_unit raddbg ../src/raddbg/raddbg_main.c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include
    sha256sum "$d"/*.o
)
for a in base fast zero wide count; do count_objects "$a"; done
for u in sqlite3 lvm raddbg; do cmp "$W/obj/count/$u.o" "$W/obj/base/$u.o"; done
```

For the separate full-equality checks, instrument a copy of each trial. The observer tests the contract on each chosen pair, including the per-row scalar `memcmp`, call weight, fallthroughs, edge work and jump cost. The compiler builds below use the original base except for the indicated include overrides.

```bash
mkdir -p "$W/trace/src/$p/x86_64"
cp "$W/fast/src/$p/x86_64/emit.c" "$W/trace/src/$p/x86_64/"
patch -d "$W/trace" -p1 < "$R/kit/trace.patch"
{ echo '#include "check.h"'
  sed '/#ifdef BUSTER_TAIL_LOG/a\            check_tail(e, b, keep, n, alias, extra);' "$R/kit/plan.h"
} > "$W/trace/plan.h"
observer afast -I"$W/trace/src" -I"$W/kit" -DBUSTER_TAIL_LOG
observer azero -I"$W/plan/src" -I"$W/trace" -I"$W/kit" -DBUSTER_TAIL_EXTRA=0 -DBUSTER_TAIL_LOG
observer awide -I"$W/plan/src" -I"$W/trace" -I"$W/kit" -DBUSTER_TAIL_EXTRA=1 -DBUSTER_TAIL_LOG
for a in fast zero wide; do
    count_objects "a$a"
    for u in sqlite3 lvm raddbg; do cmp "$W/obj/a$a/$u.o" "$W/obj/$a/$u.o"; done
done
clang -std=c17 -O2 -Wall -Wextra -Werror "$W/kit/dispatch.c" -o "$W/dispatch"
for a in base fast zero wide; do
    f="$W/obj/$a/lvm.o"
    objdump -d -Mintel --disassemble=luaV_execute "$f" | "$W/dispatch" "$f" luaV_execute > "$W/checks/$a.dispatch"
    cmp "$W/checks/base.dispatch" "$W/checks/$a.dispatch"
done
sha256sum "$W/checks"/*.dispatch
```

`size -A` gives `.text` including inter-function padding. `nm -S --radix=d` gives the body sizes. The three baseline objects have no duplicate function starts. A linear disassembly can decode embedded switch data as returns. Use the op stream for counts and the object for sizes.

```bash
(cd "$W"
for a in base fast zero wide; do
    for u in sqlite3 lvm raddbg; do
        f="obj/$a/$u.o"
        printf '%s %s\n' "$a" "$u"
        size -A "$f" | awk '$1==".text" || $1==".rodata"'
        nm -S --radix=d "$f" | awk '$3~/^[tT]$/{s+=$2;cnt++;if(visited[$1]++)exit 1}
            $4~/^(luaV_execute|yy_reduce|sqlite3VdbeExec|rd_frame)$/{print $4,$1+0,$2+0}
            END{print "functions",cnt,"bytes",s}'
    done
done)
```

## Focused tests and compiler checks

The standalone test embeds the existing B2 fixture driver, with the printed labels for ten cases. The trial patch runs the smaller five-case regression inside `--self-test`. The base must fail the positive case. The broader variants were checked against generated code, without requiring the same owner choices as the short trial.

```bash
clang "${opts[@]}" "$W/kit/returns.c" -lm -o "$W/negative"
if "$W/negative"; then exit 1; fi
clang -I"$W/fast/src" "${opts[@]}" "$W/kit/returns.c" -lm -o "$W/positive"
"$W/positive"
for extra in 0 1; do
    clang -I"$W/plan/src" -I"$W/kit" -DBUSTER_TAIL_EXTRA="$extra" "${opts[@]}" \
        src/tests/compiler/opt/b2.c -lm -o "$W/broad$extra"
    "$W/broad$extra" --self-test --exec
done

read -r -a ccflags < <(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags)
clang "${arch[@]}" "${ccflags[@]}" -Isrc -c src/buster/app/cc.c -o "$W/base-cc.o"
(cd "$W/fast"
 clang "${arch[@]}" "${ccflags[@]}" -Isrc -c src/buster/app/cc.c -o "$W/head-cc.o")
cmp "$W/base-cc.o" "$W/head-cc.o"
```

The full gates run from a Buster tree containing `best.patch`. Use an executable scratch directory on a machine with AVX-512, QEMU user mode, the documented system dependencies and Clang 23.1.4 first on `PATH`.

```bash
export BUSTER_TOOLCHAIN=path
mkdir -p build
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates
build/wf_gates --arch vector --inputs "$W/inputs" --repo "$PWD" --clang "$(command -v clang)" \
    --rad-system-headers --require-qemu --keep-tmp --tmp /dev/shm/wf5763-trial
```

## Cold counters and stage counters

Return to the base checkout. Only `.pmu` builds include [stage.h](kit/stage.h). This puts a read on either side of live DCE, matching, allocation, emission and encoding. The two consecutive reads at function entry give a calibration. The aggregate for the three B2 kernels sums them in each sample before taking the median. Production timings use uninstrumented release drivers.

```bash
build_sampler()
(
set -euo pipefail
name=$1
p=buster/compiler/opt
d="$W/stage-$name"
mkdir -p "$d/$p/x86_64" "$d/buster/app"
sed 's/^                    if (eng.opt->stats.no_memory_fns/                    stage_print();\n                    if (eng.opt->stats.no_memory_fns/' src/buster/app/opt.c > "$d/buster/app/opt.c"
sed -e '/^#include <buster\/compiler\/opt\/b2_soa.c>/i #include "stage.h"' \
    -e '/^            const WfOptEncResult r = wf_opt_enc_job/i\            const unsigned long before_enc = stage_read();' \
    -e '/^            const WfOptEncResult r = wf_opt_enc_job/a\            stage_sum[4] += stage_read() - before_enc;' \
    "src/$p/codegen.c" > "$d/$p/codegen.c"
sed -e '/^    bool ok = wf_b2_soa_live_dce(work, sf, fi, out, \&ctx);/i\
    if (stage_fd == -1) stage_begin();\
    stage_functions += 1u;\
    const unsigned long sample = stage_read();\
    const unsigned long live = stage_read();\
    stage_sum[5] += live - sample;' \
    -e '/^    bool ok = wf_b2_soa_live_dce(work, sf, fi, out, \&ctx);/a\    const unsigned long match = stage_read();\n    stage_sum[0] += match - live;' \
    -e '/^        ok = wf_b2_soa_match(work, sf, out, \&ctx);/a\        stage_sum[1] += stage_read() - match;' \
    -e '/^        ok = wf_b2_soa_ra(work, sf, out, \&ctx, record_certs);/i\        const unsigned long alloc = stage_read();' \
    -e '/^        ok = wf_b2_soa_ra(work, sf, out, \&ctx, record_certs);/a\        stage_sum[2] += stage_read() - alloc;' \
    "src/$p/b2_soa.c" > "$d/$p/b2_soa.c"
extra=()
case $name in
    base) origin=src;;
    fast) origin=$W/short;;
    zero) origin=$W/plan/src; extra=(-DBUSTER_TAIL_EXTRA=0);;
    wide) origin=$W/plan/src; extra=(-DBUSTER_TAIL_EXTRA=1);;
    *) exit 2;;
esac
sed -e '/^    WfEmit e;$/a\    const unsigned long before_emit = stage_read();' \
    -e '/^    out->op_count = e.op_count;/a\    stage_sum[3] += stage_read() - before_emit;' \
    "$origin/$p/x86_64/emit.c" > "$d/$p/x86_64/emit.c"
mapfile -d '' -t arch < "$W/flags"
read -r -a compile < <(sed -n 's/^buster-opt compile //p' src/buster/app/drivers.flags)
read -r -a link < <(sed -n 's/^buster-opt link //p' src/buster/app/drivers.flags)
clang "${arch[@]}" "${compile[@]}" "${extra[@]}" -I"$d" -I"$W/kit" -Isrc -Isrc/buster/app "$d/buster/app/opt.c" -o "$W/$name.pmu" "${link[@]:0:3}"
sha256sum "$W/$name.pmu"
)
for a in base fast zero wide; do build_sampler "$a"; done
```

On the 9700X, stage the eight drivers in one directory and make `inputs/corpus/sqlite` available relative to it. Run from that directory using the shared lock. Choose your own session owner. Each function below is one interleaved comparison and takes the lock separately. The observations go to stderr. Keep only the observations from your run when sharing logs.

```bash
export EXCLUSIVE_OWNER=your-session-name
export EXCLUSIVE_TITLE='Wavefront tail merging (#5763)'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5763
observe()
{
    date -u
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
    cat /proc/loadavg
}
locked()
{
    export -f observe "$1"
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 115 taskset -c 2 bash -c '
        set -eu
        export LC_ALL=C
        observe >&2
        cat /sys/devices/system/cpu/cpu2/{topology/thread_siblings_list,cpufreq/scaling_governor} >&2
        test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
        test "$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)" = performance
        "$@"
    ' -- "$@"
}
cold()
{
d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
trap 'rm -f "$d"/{base,fast,zero,wide}.o "$d"/profile "$d"/stat; rmdir "$d" || true; observe >&2' EXIT
flags=(-O2 --opt-strict -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -Iinputs/corpus/sqlite inputs/corpus/sqlite/sqlite3.c)
arms=(base fast zero wide)
for a in base fast zero wide; do
    ./$a.opt "${flags[@]}" -o "$d/$a.o"
    sha256sum "$d/$a.o"
    size -A "$d/$a.o" | awk -v a="$a" '$1==".text"{print "text",a,$2}'
done
groups=(
    cycles:u,cycles:k,instructions:u,branches:u
    branch-misses:u,L1-dcache-loads:u,L1-dcache-load-misses:u,L1-icache-load-misses:u
    op_cache_hit_miss.all_op_cache_accesses:u,op_cache_hit_miss.op_cache_miss:u,l2_cache_req_stat.dc_access_in_l2:u,l2_cache_req_stat.dc_hit_in_l2:u
)
for ((r=0;r<28;r++)); do
    for g in 0 1 2; do
        for j in 0 1 3 2; do
            a=${arms[$(((r+j+g)%4))]}
            perf stat -x, -o "$d/stat" -e "${groups[g]}" -- ./$a.opt "${flags[@]}" -o "$d/profile"
            cmp "$d/profile" "$d/$a.o"
            awk -F, -v r="$r" -v g="$g" -v a="$a" '$3!=""{ print r, g, a, $3, $1, $4, $5; n++ }END{if(n!=4)exit 1}' "$d/stat"
        done
    done
done
}
stages()
{
d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
trap 'rm -f "$d"/{base,fast,zero,wide}.o "$d"/profile "$d"/log; rmdir "$d" || true; observe >&2' EXIT
flags=(-O2 --opt-strict -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -Iinputs/corpus/sqlite inputs/corpus/sqlite/sqlite3.c)
arms=(base fast zero wide)
for a in base fast zero wide; do
    ./$a.opt "${flags[@]}" -o "$d/$a.o"
    sha256sum "$d/$a.o"
done
for ((r=0;r<28;r++)); do
    for j in 0 1 3 2; do
        a=${arms[$(((r+j)%4))]}
        ./$a.pmu "${flags[@]}" -o "$d/profile" 2> "$d/log" || { cat "$d/log" >&2; exit 1; }
        cmp "$d/profile" "$d/$a.o"
        printf '%s\t%s\t' "$r" "$a"; grep '^stages' "$d/log"
    done
done
}
locked cold > cold.txt 2> cold.log
locked stages > stages.txt 2> stages.log
```

The 28 rounds rotate a four-position Williams design. `cold.txt` starts with hashes and text sizes. Remaining fields give zero-based round and group, version, event, count, event run time and percent scheduled. `stages.txt` starts with hashes, then round, version, `stages`, direct-read flag, number of functions, live DCE, match, register allocation, K-Emit, K-Enc, calibration. The last six are user cycles summed over the unit. Run medians per version over all 28 rounds, with the mean of ranks 14 and 15 for even samples.

## Compile throughput

This is the separate, uninstrumented comparison against the committed base. Apply `best.patch` in a clean branch at the pin and commit it following Buster's contributor rules. The sweep builds by revision. Use the new commit ID in place of the local trial ID. See [the timing guide](https://github.com/buster14a/buster/blob/efa06771c645c3a8c8e7e46de0f3f26d1d9bf397/docs/commands/wavefront-timing.md) for running one 9700X campaign and interpreting the copies and retests.

```bash
export BUSTER_TOOLCHAIN=path BUSTER_SWEEP_DRIVER=buster-opt
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
export BUSTER_SWEEP_BASE=efa06771c645c3a8c8e7e46de0f3f26d1d9bf397
clang -O2 -Wall -Wextra -Werror src/buster/tools/dev/bench.c -o build/wf_bench -lm
sw=build/sweep-5763-trial
build/wf_bench --sweep build "$sw" "$W/inputs" "$(git rev-parse HEAD)"
build/wf_bench --sweep --clocks send "$sw" "$EXCLUSIVE_OWNER" "$EXCLUSIVE_TITLE" "$EXCLUSIVE_LINK"
build/wf_bench --sweep report "$sw"
```

## Runtime builds and controls

From the base tree with `base.opt`, `fast.opt`, `zero.opt` and `wide.opt` as above, build one set of benchmarks per compiler, plus a Clang reference. The order file is the 33 names from [opt_bench.c](https://github.com/buster14a/buster/blob/efa06771c645c3a8c8e7e46de0f3f26d1d9bf397/src/buster/tools/dev/opt_bench.c#L1391-L1416), then the reverse and the same Fisher–Yates permutation, seed 20261212. The C wrapper uses that translation unit for the paired statistics and uses counters enabled at `exec` as in the #6075 measurements. SQLite `mix1` and the five Lua scripts are the #5521 whole-program suite. The additional SQLite `main` and RAD `radbin` runs follow the #5520 scoreboard.

```bash
curl -fsSL https://raw.githubusercontent.com/sqlite/sqlite/version-3.53.2/test/speedtest1.c -o "$W/speedtest1.c"
(cd "$W"; echo 'b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675  speedtest1.c' | sha256sum -c -)
make_programs()
(
set -euo pipefail
cc=$1
shift
repo=$PWD
cd "$W"
mkdir -p common suite data
if [[ $cc == common ]]; then
    for p in 0 1040 2096 528 1056 1584 2112 2640 3168 3696; do
        clang -DWF_PAD_BYTES=$p -c "$repo/src/buster/tools/dev/pad.c" -o common/pad$p.o
    done
    mkdir -p lua
    cp "$repo"/src/samples/compiler/lua/{arithmetic,calls,closures,strings,tables}.lua lua/
    clang -g -O0 -no-pie -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION inputs/corpus/sqlite/{sqlite3,shell}.c -o common/debug -lm -ldl
    sha256sum common/debug lua/* speedtest1.c
    exit 0
fi
o="$W/obj/$cc"
mkdir -p "$o/lua"
if [[ $cc == c23x ]]; then
    driver=(clang -O2)
else
    driver=("$W/$cc.opt" -O2 --opt-strict --opt-verify)
fi
sql=inputs/corpus/sqlite
defs=(-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -I"$sql")
more=(-std=gnu17 -ffp-contract=off -fno-pie -w)
if [[ $# = 0 ]]; then set -- mix1 lua main rad; fi
for b; do
    case "$b" in
    mix1)
        "${driver[@]}" -c "${defs[@]}" -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "$sql/sqlite3.c" -o "$o/mix-sqlite3.o"
        "${driver[@]}" -c "${defs[@]}" -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE speedtest1.c -o "$o/mix-speedtest1.o";;
    main)
        "${driver[@]}" -c "${more[@]}" -march=x86-64-v3 "${defs[@]}" "$sql/sqlite3.c" -o "$o/std-sqlite3.o"
        "${driver[@]}" -c "${more[@]}" -march=x86-64-v3 "${defs[@]}" speedtest1.c -o "$o/std-speedtest1.o";;
    lua)
        read -r -a names < kit/lua.order
        files=()
        for u in "${names[@]}"; do files+=("$W/inputs/lua/src/$u.c"); done
        (cd "$o/lua"; "${driver[@]}" -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX "${files[@]}");;
    rad)
        (cd inputs/raddebugger/build
         "${driver[@]}" -c "${more[@]}" -march=x86-64 -fno-strict-aliasing -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include ../src/radbin/radbin_main.c -o "$o/rad.o");;
    *) exit 2;;
    esac
    k=0
    for p in 0 1040 2096; do
        libs=(-lm -ldl)
        case "$b" in
        mix1) objs=(common/pad$p.o "$o/mix-sqlite3.o" "$o/mix-speedtest1.o");;
        main) objs=(common/pad$p.o "$o/std-sqlite3.o" "$o/std-speedtest1.o");;
        lua) objs=()
            read -ra names < <(sed -n "$((1+k))p" kit/lua.order)
            for u in "${names[@]}"; do objs+=("$o/lua/$u.o"); done;;
        rad) objs=(common/pad$p.o "$o/rad.o"); libs+=(-lpthread -lrt);;
        esac
        f="suite/$cc.$b.$k"
        clang -no-pie "${objs[@]}" -o "$f" "${libs[@]}"
        printf '%s\t%s\t%s\t' "$cc" "$b" "$k"
        size -A "$f" | awk '$1==".text"{printf "%s\t",$2}'
        sha256sum "$f"
        k=$((k+1))
    done
done
)
for a in common c23x base fast zero wide; do make_programs "$a" > "$W/checks/$a.build"; done
clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$W/kit/trial.c" -lm -o "$W/trial"
clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$W/kit/paired.c" -lm -o "$W/paired"
```

Copy `trial`, `suite/`, `lua/` and `common/debug` to a private 9700X directory. Keep equal-length executable names. The RAD check compares its entire RDI file with one generated on the same host and at the same path by the reference build. The path of the original debug input enters the debug info. The locations on disk and linker's version can change executable hashes.

Reuse `locked` above, in the directory containing `trial`. One placement of one paired comparison is a run. At that placement the program alternates the order of the two arms on each of 25 rounds, with a different starting arm on alternate workloads. Before any timing it checks each program against Clang. Each timed invocation must exit successfully. All answers except `mix1` are also compared on every timed invocation. The frozen `mix1` invocation omits `--verify` for timing and checks its known digest in the warm-up.

```bash
comparison()
{
    d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
    trap 'rmdir "$d" || true; observe >&2' EXIT
    ./trial base "$1" "$2" 25 "$d" mix1 arithmetic calls closures strings tables main rad
}
mkdir -p runtime
for a in base fast zero wide; do
    for k in 0 1 2; do
        locked comparison "$a" "$k" > "runtime/$a.$k.tsv" 2> "runtime/$a.$k.log"
    done
done
```

Each row identifies workload, placement, round, step, arm and build. The next fields are elapsed ns, user and system microseconds, voluntary and involuntary context switches. The four triples are value, enabled and running ns for user cycles, instructions, branches and misses. All four must be continuously scheduled. Use `"$W/paired" runtime` from the directory above the results. `paired` checks the labels, full round order, file length and counter coverage. For the control alone use `"$W/paired" runtime 1`.

At a placement, each ratio is the candidate median divided by the control median. The tables also report the median of within-round ratios. `wob_compute_stats` gives a paired 10,000-resample percentile interval for the first statistic and the paired Wilcoxon result. The workload point estimate is the median of the three placement ratios. For the six-way geometric mean the bootstrap resamples whole paired rounds jointly for the six tasks at a given placement and independently between placements. Intervals describe these three fixed placements. They do not measure other link layouts.
