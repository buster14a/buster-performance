# Reproduce the census, object comparison and 9700X measurements

The code in `kit/` is a measurement fixture. Keep the scratch directory outside both checkouts. Commands below are Bash, starting at the root of [Buster at efa06771c](https://github.com/buster14a/buster/tree/efa06771c645c3a8c8e7e46de0f3f26d1d9bf397). Set `R` to the absolute path of this record in a full buster-performance checkout. Set `W` to an empty scratch directory and export it. Use one Bash session for the local builds. The sections that explicitly run on the 9700X use a separate shell on that host.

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
git -C "$R" cat-file -e 59c3f46de23dbc87cc343736746559345f09fe6d^{commit} 2>/dev/null ||
    git -C "$R" fetch --no-tags origin 59c3f46de23dbc87cc343736746559345f09fe6d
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

To inspect the 78 dispatch predecessors in `luaV_execute`, print every field after appending the separate moves. The order of the fields within a row is `op, width, cc_scale, flags, dst_reg, src0_reg, src1_reg, idx_reg, disp, imm32`. Sort on the complete sequences, with lengths but without block numbers. This produces the groups of 1, 25 and 52 in both views.

```bash
clang "${opts[@]}" -DBUSTER_FETCH_ROWS "$W/kit/census.c" -lm -o "$W/ir/dispatch_paths"
observer paths -DBUSTER_FETCH_ROWS -I"$W/count" -I"$W/kit"
"$W/ir/dispatch_paths" "$W/ir/lvm.wfir" 2> "$W/raw/paths-dump.tsv"
"$W/paths.opt" -O2 --opt-strict --opt-verify -c "$W/inputs/lua/src/lvm.c" -w -std=gnu99 \
    -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -o "$W/paths.o" 2> "$W/raw/paths-count.tsv"
cmp "$W/paths.o" "$W/obj/base/lvm.o"
for v in dump count; do
    grep '^fetch' "$W/raw/paths-$v.tsv" > "$W/raw/fetch-$v.tsv"
    grep -v '^fetch' "$W/raw/paths-$v.tsv" | cmp - "$R/census/$v-lvm.tsv"
    cut -f5- "$W/raw/fetch-$v.tsv" | sort | uniq -c
done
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

The [emission observer](kit/emit.h) runs immediately before the encoder’s output is appended to the object. Its rows give the symbol name, encoded body bytes, K-Enc input rows, returns, direct unconditional jumps, conditional jumps, indirect jumps, direct calls, indirect calls, tables and entries. It must leave the entire object unchanged.

```bash
p=buster/compiler/opt
d="$W/diag"
mkdir -p "$d/$p"
sed -e '/#include <buster\/compiler\/opt\/period.c>/a #include "emit.h"' \
    -e '/wf_opt_codegen_append(cg, eng, fn, \&emit, relocs, r.reloc_count, start, r.bytes);/i\                log_emission(\&cg->mod, \&cg->mod.funcs[built], \&emit, r.bytes);' \
    "src/$p/codegen.c" > "$d/$p/codegen.c"
for a in base fast zero wide; do
    case $a in
    base) more=();;
    fast) more=(-I"$W/fast/src");;
    zero) more=(-I"$W/plan/src" -DBUSTER_TAIL_EXTRA=0);;
    wide) more=(-I"$W/plan/src" -DBUSTER_TAIL_EXTRA=1);;
    esac
    observer "e$a" -I"$d" -I"$W/kit" "${more[@]}"
    count_objects "e$a"
    for u in sqlite3 lvm raddbg; do
        cmp "$W/obj/$a/$u.o" "$W/obj/e$a/$u.o"
        cmp "$W/raw/e$a-$u.tsv" "$R/bytes/emit/$a-$u.tsv"
    done
done
```

### Repeating the count on newer main

The time measurements stay pinned. To check for drift, use another scratch directory and [`560d650c9`](https://github.com/buster14a/buster/tree/560d650c9f636f49f7e87ac10687f62c8c5779d1) in place of that checkout and revision test. Use the same input paths, sysroot, speedtest1 source and Clang-built harness objects. Run the dump and production commands again, including the audits, then the runtime builds below. From that scratch directory, check the following. The driver binaries have changed. Both censuses, all nine merge lists, four normalized dispatch bodies, 164 optimized objects and 48 linked programs still agree with the timing inputs.

```bash
sha256sum --quiet -c "$R/checks/main-560d650c9.sha"
sha256sum --quiet -c "$R/bytes/objects.sha"
grep -v 'suite/c23x' "$R/checks/binaries.sha" | sha256sum --quiet -c -
sha256sum --quiet -c "$R/checks/dispatch.sha"
for v in dump count; do cmp "raw/fetch-$v.tsv" "$R/census/fetch-$v.tsv"; done
for u in sqlite3 lvm raddbg; do
    cmp "raw/dump-$u.tsv" "$R/census/dump-$u.tsv"
    cmp "raw/count-$u.tsv" "$R/census/count-$u.tsv"
    for a in fast zero wide; do cmp "raw/a$a-$u.tsv" "$R/bytes/$a-$u.tsv"; done
done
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

For [the boundary test](kit/guard.c) give the lookup two inputs ending at separate unreadable pages. For each of the three lengths test equality, vary each bit alone and check rejection for entry blocks, cycle flags, page guards, incoming work on either side, and a predecessor that can fall through. The two negative controls deliberately substitute an unmasked read on just one side. Each must fault in the two-row case on this Linux host.

```bash
clang -I"$W/fast/src" "${opts[@]}" "$R/kit/guard.c" -lm -o "$W/guard"
"$W/guard"
(
ulimit -c 0
for site in m other; do
    dest="$W/without-mask-$site"
    p=buster/compiler/opt/x86_64
    mkdir -p "$dest/$p"
    sed "s/_mm512_maskz_loadu_epi64(k, $site)/_mm512_loadu_si512($site)/" \
        "$W/fast/src/$p/emit.c" > "$dest/$p/emit.c"
    clang -I"$dest" -I"$W/fast/src" "${opts[@]}" "$R/kit/guard.c" -lm -o "$dest/guard"
    rc=0
    "$dest/guard" || rc=$?
    echo "$site: exit $rc"
    test "$rc" = 139
done
)
```

The [computed-goto fixture](kit/threaded.c) builds separately from its Clang switch oracle. Check the object as well as all 65,536 results. Its census must still find repeated tails into the indirect branch and zero rows after protecting dispatch.

```bash
clang -std=c17 -O2 -march=x86-64-v3 -maes -Isrc -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function \
    src/tests/compiler/objcheck.c -o "$W/wf_objcheck"
(
d=$W/thread
mkdir -p "$d"
cd "$d"
clang -DBUSTER_THREAD_TEST -O2 -Wall -Wextra -Werror -c "$R/kit/threaded.c" -o oracle.o
for a in base fast zero wide count; do
    driver="$W/$a.opt"
    "$driver" -O2 -std=gnu17 -c --opt-strict --opt-verify "$R/kit/threaded.c" -o "$a.o" 2> "$a.log"
    cmp base.o "$a.o"
    sha256sum "$a.o"
    if test "$a" != count; then
        clang -no-pie oracle.o "$a.o" -o "$a.out"
        "./$a.out"
    fi
done
"$W/wf_objcheck" base.o
cat count.log
)
```

The full gates run from a Buster tree containing `best.patch`. Use an executable scratch directory on a machine with AVX-512, QEMU user mode, the documented system dependencies and Clang 23.1.4 first on `PATH`.

```bash
export BUSTER_TOOLCHAIN=path
mkdir -p "$W/gate"
git archive HEAD | tar xf - -C "$W/gate"
patch -d "$W/gate" -p1 < "$R/kit/best.patch"
(
cd "$W/gate"
mkdir -p build
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates
build/wf_gates --arch vector --inputs "$W/inputs" --repo "$PWD" --clang "$(command -v clang)" \
    --rad-system-headers --require-qemu --keep-tmp --tmp /dev/shm/wf5763-trial
)
```

For the extra checks, install Csmith and its headers from Debian 13. Build [YARPGen at 1adb290f4](https://github.com/intel/yarpgen/tree/1adb290f453505838f3aa33dc571f292b0c1810f) with CMake, GCC and its default options in `$W/yarp-build`. The gate covers the first 160 Csmith seeds. Use the same host flags for the remaining differential tests. The object checker also covered the 41 optimized objects per build collected below.

```bash
(
cd "$W/gate"
for list in msan tsan,csmith,number,gen; do
    build/wf_gates --only "$list" --arch vector --inputs "$W/inputs" --repo "$PWD" --clang "$(command -v clang)" \
        --rad-system-headers --require-qemu --keep-tmp --tmp "/dev/shm/wf5763-${list%%,*}"
done
)
d=$W/difftools
mkdir -p "$d"
clang -std=c17 -O2 -march=x86-64-v3 -maes -Isrc -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function src/tests/compiler/objcheck.c -o "$d/wf_objcheck"
clang -O2 -Wall -Wextra -Werror src/tests/compiler/opt/diff.c -o "$d/wf_opt_diff"
read -r -a link < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)
clang "$W/head-cc.o" -o "$d/buster-cc" "${link[@]}"
cp "$W/fast.opt" "$d/buster-opt"
diff_options=(--wf-cc "$d/buster-cc" --wf-opt "$d/buster-opt" --objcheck "$d/wf_objcheck" --clang "$(command -v clang)" --jobs 2)
yarp=(yarpgen --seeds 1..1400 --known src/samples/compiler/opt/exec/yarpgen_known.tsv --yarpgen "$W/yarp-build/yarpgen")
csmith=(csmith --seeds 161..1000)
# Expect a failing diagnostic comparison and two failures for Csmith 803 with the original code.
if "$d/wf_opt_diff" "${yarp[@]}" "${diff_options[@]}"; then exit 1; fi
if "$d/wf_opt_diff" "${csmith[@]}" "${diff_options[@]}"; then exit 1; fi
```

Compare the 104 actual reasons in the [original output](checks/yarpgen-before.log) with the unmodified expectation file, independently of `wf_opt_diff`. Only the generated source location differs.

```bash
(
    list=src/samples/compiler/opt/exec/yarpgen_known.tsv
    awk '/^  FAIL [0-9]+: O[0-3] is refused:/ {
        seed=$2+0
        level=$3
        sub(/^  FAIL [0-9]+: O[0-3] is refused: [^:]+\/case.c:[0-9]+: error: /, "")
        sub(/, and [^ ]+ lists it for #.*/, "")
        print seed "\t" level "\trefused: " $0
    }' "$R/checks/yarpgen-before.log" | sort > "$W/reasons.tsv"
    test "$(wc -l < "$W/reasons.tsv")" -eq 104
    awk -F'\t' '$1~/^[0-9]+$/{print $1 "\t" $2 "\t" $3}' "$list" | sort |cmp - "$W/reasons.tsv"
)
```

Run [the fixes build commands](fixes/README.md#reproduction) to create the fixed harness source and a second copy of the experiment with the B1 fix. For YARPGen keep both original compilers and use only the corrected harness. For Csmith retain the same `buster-cc`, add the B1 guard to the short trial, and change nothing in the expected results. The fixed version is a diagnostic control. No timing uses this combined build.

```bash
d=$W/difftools
clang -O2 -Wall -Wextra -Werror "$W/fixed/src/tests/compiler/opt/diff.c" -o "$d/wf_opt_diff_our_fix"
(cd "$d"; sha256sum --quiet -c "$R/checks/diff-after.sha")
diff_options=(--wf-cc "$d/buster-cc" --wf-opt "$d/buster-opt" --objcheck "$d/wf_objcheck" --clang "$(command -v clang)" --jobs 1)
# A reference timeout for an expected refusal also fails this check. See the disjoint runs below.
"$d/wf_opt_diff_our_fix" "${yarp[@]}" "${diff_options[@]}" || echo "Inspect YARPGen failures and timeouts before continuing"
diff_options=(--wf-cc "$d/buster-cc" --wf-opt "$W/trialfix.opt" --objcheck "$d/wf_objcheck" --clang "$(command -v clang)" --jobs 2)
"$d/wf_opt_diff_our_fix" "${csmith[@]}" "${diff_options[@]}"
```

In two-worker runs the Cloud host's Clang `-O2` reference hit its five-second execution limit on four programs, including expected refusals. [One attempt had compilations in parallel](checks/yarpgen-contended.log), [one had no other build](checks/yarpgen-two.log). The harness requires an entry for a known failure to be exercised. It correctly failed these runs.

For a separate [native check of seeds 80–119](checks/yarpgen-native.log), including 86 and 108, copy the files listed in [the manifest](checks/yarpgen-native.sha) from the scratch directory to a private 9700X directory. Set `difftools/known.tsv` to an exact copy of `src/samples/compiler/opt/exec/yarpgen_known.tsv`, and `difftools/runner.sha` to the manifest. Use [the lock](#cold-counters-and-stage-counters) and run one worker as follows. Use the same compiler, YARPGen generator and harness binaries, and the same limits. The per-range expectation list includes **every** entry in the original file for a seed in that range.

```bash
check_range()
{
    trap 'observe >&2' EXIT
    d=$PWD/difftools
    cc="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
    export TMPDIR="$PWD/difftools"
    "$cc" --version | head -1
    sha256sum --quiet -c "$d/runner.sha"
    awk -F'\t' '$1~/^[0-9]+$/ && $1>=80 && $1<=119' "$d/known.tsv" > "$d/80-119.tsv"
    test "$(wc -l < "$d/80-119.tsv")" = 12
    "$d/wf_opt_diff_our_fix" yarpgen --seeds 80..119 --known "$d/80-119.tsv" --yarpgen "$PWD/yarp-build/yarpgen" \
        --wf-cc "$d/buster-cc" --wf-opt "$d/buster-opt" --objcheck "$d/wf_objcheck" --clang "$cc" --jobs 1
}
locked check_range
```

The [host log](checks/yarpgen-native-host.log) records the check. It ran 30 programs at all four levels with 27 correct and three expected refusals each, including both large programs. The other ten seeds coincide with the ten for which the first Cloud run had no reference in this range.

### YARPGen in six disjoint ranges

The [serial run](checks/yarpgen-serial.log) still timed out on four Clang programs. This time three of them (86, 108, 926) had entries in the list. In one two-worker run, seed 1391 also timed out. For a comparison that exercises the entire list, split the same 1,400 seeds into six ranges. Run the three short ranges covering those seeds on the 9700X. The range 80–119 in the trial is the [completed native run](checks/yarpgen-native.log) above. Keep the binary, time limits and all expected reasons fixed. Use both the unmodified short trial with the corrected diagnostic matcher (`trial`) and the [separate fixes](fixes/README.md) with no sharing (`fixes`). See [the progress and remaining ranges](yarpgen/README.md). The complete disjoint run is a recipe for a successor. Only 80–119 on the trial ran in this form.

First prepare [the extra driver set](fixes/native.sha) after the [fixes build](fixes/README.md#reproduction). Then run the long ranges on the build host.

```bash
cd "$W/gate"
src=src/samples/compiler/opt/exec/yarpgen_known.tsv
d=$W/diag-harness
mkdir -p "$d"
cp "$W/fixed.opt" "$d/buster-opt"
read -r -a cclink < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)
clang "$W/fixed/cc.o" -o "$d/buster-cc" "${cclink[@]}"
cp "$W/difftools/wf_opt_diff_our_fix" "$d/wf_opt_diff"
cp "$W/difftools/wf_objcheck" "$d/"
for name in difftools diag-harness;do cp "$src" "$W/$name/known.tsv";done
cp "$R/checks/yarpgen-native.sha" "$W/difftools/runner.sha"
cp "$R/fixes/native.sha" "$d/runner.sha"
(cd "$W"; sha256sum --quiet -c difftools/runner.sha;sha256sum --quiet -c diag-harness/runner.sha)
for pass in difftools diag-harness; do
    if [[ $pass == difftools ]]; then driver=wf_opt_diff_our_fix;name=trial;else driver=wf_opt_diff;name=fixes;fi
    d="$W/$pass"
    src=src/samples/compiler/opt/exec/yarpgen_known.tsv
    for range in 1:79 120:915 936:1380; do
        a=${range%:*}
        b=${range#*:}
        list="$d/$a-$b.tsv"
        awk -v a="$a" -v b="$b" -F'\t' '$1~/^[0-9]+$/ && $1>=a && $1<=b' "$src" > "$list"
        log="$W/checks/y-$name-$a-$b.log"
        echo "$log $(date -u +%T)"
        "$d/$driver" yarpgen --seeds "$a..$b" --known "$list" --yarpgen "$W/yarp-build/yarpgen" \
            --wf-cc "$d/buster-cc" --wf-opt "$d/buster-opt" --objcheck "$d/wf_objcheck" --clang "$(command -v clang)" --jobs 2 > "$log" 2>&1 || { tail -14 "$log"; exit 1; }
        tail -6 "$log"
    done
done
```

Put the files listed in both manifests under their relative paths in the same private host directory as above. Copy the manifests as `difftools/runner.sha` and `diag-harness/runner.sha`. Use the same `locked` function on the 9700X in separate holds. The commands below include the first range already shown above. Run it only once.

```bash
range_native()
{
    trap 'observe >&2' EXIT
    root=$PWD
    cc="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
    a=$2
    b=$3
    if [[ $1 == trial ]]; then
        d=$root/difftools
        driver=wf_opt_diff_our_fix
    else
        d=$root/diag-harness
        driver=wf_opt_diff
    fi
    export TMPDIR="$d"
    "$cc" --version | head -1
    sha256sum --quiet -c "$d/runner.sha"
    list="$d/$a-$b.tsv"
    awk -v a="$a" -v b="$b" -F'\t' '$1~/^[0-9]+$/ && $1>=a && $1<=b' "$d/known.tsv" > "$list"
    "$d/$driver" yarpgen --seeds "$a..$b" --known "$list" --yarpgen "$root/yarp-build/yarpgen" \
        --wf-cc "$d/buster-cc" --wf-opt "$d/buster-opt" --objcheck "$d/wf_objcheck" --clang "$cc" --jobs 1
}
mkdir -p data
for name in trial fixes;do
    for range in 80:119 916:935 1381:1400;do
        a=${range%:*}
        b=${range#*:}
        t=data/y-$name-$a-$b
        locked range_native "$name" "$a" "$b" > "$t.txt" 2> "$t.log"
    done
done
```

### Comparing the full object inventories

Run two additional comparisons with the in-tree `--parent-cc` and `--parent-opt` mode of the object gate. First, compare the ordinary short trial with the [diagnostic build](kit/trace.patch) that independently checks its decisions (`afast`). Its scalar comparisons and checks on entry paths, heat, dispatch, predecessors and argument packs must all hold. The emitted files must agree with the uninstrumented trial. Second, compare the separate fixes with their base at `560d650c9`. Include the extra `equiv` gate for each current tree. The machine-code equivalence check has its own list of expected outcomes.

Use the trial and fixes source trees for `trial` and `fixes`, respectively. The former is a checkout containing only `best.patch` over the original revision. The latter is `560d650c9` with `fixes.patch`. Set both variables to absolute paths. The base drivers here come from the earlier build commands, which also give `current.opt` and `current/cc.o` in the [fixes recipe](fixes/README.md#reproduction).

```bash
export BUSTER_TOOLCHAIN=path
mkdir -p "$W/audit-ref" "$W/pre-fixes"
cp "$W/difftools/buster-cc" "$W/audit-ref/buster-cc"
cp "$W/afast.opt" "$W/audit-ref/buster-opt"
read -r -a cclink < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)
clang "$W/current/cc.o" -o "$W/pre-fixes/buster-cc" "${cclink[@]}"
cp "$W/current.opt" "$W/pre-fixes/buster-opt"
(cd "$W"; sha256sum --quiet -c "$R/checks/comparisons.sha")
pair_check()
(
    side=$1
    ref=$3
    cd "$2"
    mkdir -p build
    clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates
    build/wf_gates --only objcheck,equiv --arch vector --inputs "$W/inputs" --repo "$PWD" --clang "$(command -v clang)" \
        --rad-system-headers --require-qemu --keep-tmp --tmp "/dev/shm/wf5763-$side" \
        --parent-cc "$ref/buster-cc" --parent-opt "$ref/buster-opt"
)
pair_check audit "$trial" "$W/audit-ref"
pair_check before-after "$fixes" "$W/pre-fixes"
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
if [[ ${1:-} == extra ]]; then
    groups=(ic_tag_hit_miss.all_instruction_cache_accesses:u,ic_tag_hit_miss.instruction_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u)
fi
for ((r=0;r<28;r++)); do
    for g in "${!groups[@]}"; do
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
locked cold extra > icache.txt 2> icache.log
```

The 28 rounds rotate a four-position Williams design. `cold.txt` starts with hashes and text sizes. Remaining fields give zero-based round and group, version, event, count, event run time and percent scheduled. `icache.txt` has the same layout with a separate set of four events, including the documented instruction-cache miss count. `stages.txt` starts with hashes, then round, version, `stages`, direct-read flag, number of functions, live DCE, match, register allocation, K-Emit, K-Enc, calibration. The last six are user cycles summed over the unit. Run medians per version over all 28 rounds, with the mean of ranks 14 and 15 for even samples.

## Compile throughput

This is the separate, uninstrumented comparison against the committed base. Apply `best.patch` in a clean branch at the pin and commit it following Buster's contributor rules. The sweep builds by revision. Use the new commit ID in place of the local trial ID. See [the timing guide](https://github.com/buster14a/buster/blob/efa06771c645c3a8c8e7e46de0f3f26d1d9bf397/docs/commands/wavefront-timing.md) for running one 9700X campaign and interpreting the copies and retests.

Run the sweep section on the build host in that separate branch. Export the three `EXCLUSIVE_*` variables there as well. This section assumes a configured path to `benchpress` and an available slot in its shared queue. Poll with the last command, leaving the send command to run just once. The report exits 3 while work is pending, 1 for a completed run over the limit or a command failure, and 0 for a pass. Inspect the output on any failure. A completed report must account for all placements and every required retest.

```bash
export BUSTER_TOOLCHAIN=path BUSTER_SWEEP_DRIVER=buster-opt
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
export BUSTER_SWEEP_BASE=efa06771c645c3a8c8e7e46de0f3f26d1d9bf397
mkdir -p build
clang -O2 -Wall -Wextra -Werror src/buster/tools/dev/bench.c -o build/wf_bench -lm
sw=build/sweep-5763-trial
build/wf_bench --sweep build "$sw" "$W/inputs" "$(git rev-parse HEAD)"
build/wf_bench --sweep --clocks send "$sw" "$EXCLUSIVE_OWNER" "$EXCLUSIVE_TITLE" "$EXCLUSIVE_LINK"
rc=0
build/wf_bench --sweep report "$sw" || rc=$?
echo "report status $rc"
```

To check the [saved report](sweep/report.txt) locally, return to the base checkout. [This adapter](kit/sweep.c) replaces the network fetch with the saved files. It invokes the original `wf_bench` routines for reading samples, checking completion and early stopping, calculating ratios, choosing retests and printing the results. The saved files include [the compiler placements](sweep/build.log), [each executable's hash](sweep/manifest), [the source trees](sweep/revisions), [the raw samples](sweep/results/raw), [hold summaries](sweep/results/holds.log) and [the runner clock events](sweep/results/clocks.tsv). The remote runner used the source at the base. I collected the report with the newer harness from `e03e5b4b8`, which changed `--pair`. The sweep reader is unchanged.

```bash
clang -std=gnu17 -O0 -Isrc -Wall -Wextra -Werror "$R/kit/sweep.c" -lm -o "$W/sweep"
check_report()
(
    rc=0
    "$W/sweep" "$1" > "$W/reprint.log" || rc=$?
    cmp "$W/reprint.log" "$1/report.txt"
    case "$rc" in
        0) grep -F 'Within the 1% gate' "$W/reprint.log" ;;
        1) grep -F '**Over the 1% gate**' "$W/reprint.log" ;;
        *) exit "$rc" ;;
    esac
)
check_report "$R/sweep"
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
    if [[ $cc == left || $cc == rght ]]; then driver=(placed_driver "${driver[@]}"); fi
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
for a in base fast zero wide; do
    "$W/wf_objcheck" "$W/obj/$a/"{*.o,lua/*.o}
done
clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$W/kit/trial.c" -lm -o "$W/trial"
clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$W/kit/paired.c" -lm -o "$W/paired"
```

Copy `trial`, `suite/`, `lua/` and `common/debug` to a private 9700X directory. Keep equal-length executable names. The RAD check compares its entire RDI file with one generated on the same host and at the same path by the reference build. The original debug input records `/workspace/scratch` as the build directory. Use `-fdebug-compilation-dir=/workspace/scratch` for that one Clang `-g` command in another directory to reproduce its hash. The linker's version can also change the hashes. A separate checkout reproduced all 164 optimized objects, the 60 executable hashes and the eight production and instrumented driver hashes.

Reuse `locked` above, in the directory containing `trial`. One placement of one paired comparison is a run. At that placement the program alternates the order of the two arms on each of 25 rounds, with a different starting arm on alternate workloads. Before any timing it checks each program against Clang. Each timed invocation must exit successfully. All answers except `mix1` are also compared on every timed invocation. The frozen `mix1` invocation omits `--verify` for timing and checks its known digest in the warm-up.

```bash
comparison()
{
    d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
    trap 'rmdir "$d" || true; observe >&2' EXIT
    ./trial base "$1" "$2" 25 "$d" mix1 arithmetic calls closures strings tables main rad
}
mkdir -p data/runtime
for a in base fast zero wide; do
    for k in 0 1 2; do
        locked comparison "$a" "$k" > "data/runtime/$a.$k.tsv" 2> "data/runtime/$a.$k.log"
    done
done
```

Each row identifies workload, placement, round, step, arm and build. The next fields are elapsed ns, user and system microseconds, voluntary and involuntary context switches. The four triples are value, enabled and running ns for user cycles, instructions, branches and misses. All four must be continuously scheduled. Use `"$W/paired" runtime` from the directory above the results. `paired` checks the labels, full round order, file length and counter coverage.

At a placement, each ratio is the candidate median divided by the control median. The tables also report the median of within-round ratios. `wob_compute_stats` gives a paired 10,000-resample percentile interval for the first statistic and the paired Wilcoxon result. The workload point estimate is the median of the three placement ratios. For the six-way geometric mean the bootstrap resamples whole paired rounds jointly for the six tasks at a given placement and independently between placements. Intervals describe these three fixed placements. They do not measure other link layouts.

## Placement and cache controls

Build two controls in the base checkout. First, use the same timing harness with the four raw events from the 9700X's `perf list --details`. They count instruction-cache accesses and misses, then Op-Cache accesses and misses. [The patch](kit/cache.patch) changes the two-way schedule to four arms in Williams order. Second, move the linked code without changing any input from the compiler. Place enough padding before the 33 objects of the short-return build to restore the address of `luaV_execute` in each base executable. Check those addresses. This moves the other functions too.

```bash
patch -o "$W/kit/cache.c" "$W/kit/trial.c" < "$W/kit/cache.patch"
clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$W/kit/cache.c" -lm -o "$W/cache"
clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$W/kit/compiler.c" -lm -o "$W/compiler"
(
repo=$PWD
cd "$W"
entry()
{
    nm -S --radix=d "$1" | awk '$4=="luaV_execute"{print $1+0}'
}
for k in 0 1 2; do
    base=$(entry "suite/base.lua.$k")
    start=$(entry "suite/fast.lua.$k")
    p=$((base - start))
    test "$p" -gt 0
    clang -DWF_PAD_BYTES=$p -c "$repo/src/buster/tools/dev/pad.c" -o common/pad$p.o
    read -ra names < <(sed -n "$((1+k))p" kit/lua.order)
    objs=()
    for u in "${names[@]}"; do objs+=("obj/fast/lua/$u.o"); done
    clang -no-pie "common/pad$p.o" "${objs[@]}" -o "suite/hold.lua.$k" -lm -ldl
    test "$(entry "suite/hold.lua.$k")" -eq "$base"
    printf 'order %d pad %d\n' "$k" "$p"
    for a in base fast hold; do
        nm -S --radix=d "suite/$a.lua.$k"|awk '$4=="luaV_execute"{print $1+0,$2+0}'
        sha256sum "suite/$a.lua.$k"
    done
done
)
```

On the 9700X copy `cache` beside `trial` and the three `hold.lua.*` files into `suite/`. Each placement takes the lock separately.

```bash
cache_run()
{
    d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
    trap 'rmdir "$d" || true; observe >&2' EXIT
    ./cache base fast "$1" 28 "$d" mix1 arithmetic calls closures strings tables main rad
}
layout_run()
{
    d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
    trap 'rmdir "$d" || true; observe >&2' EXIT
    ./trial fast hold "$1" 25 "$d" arithmetic calls closures strings tables
}
mkdir -p data/cache data/layout
for k in 0 1 2; do
    locked cache_run "$k" > "data/cache/all.$k.tsv" 2> "data/cache/all.$k.log"
    locked layout_run "$k" > "data/layout/hold.$k.tsv" 2> "data/layout/hold.$k.log"
done
```

## Holding every function address fixed and varying the gaps

These are two separate controls. Use the same `observer`, `make_programs` and input paths on the build host. The extra code in [place.h](kit/place.h) only changes placement in the generated programs. It has no part in any compile timing.

* **Fixed addresses** (`fill`). For each driver invocation on base, write the name ID, start and length of each emitted function. On the short-return build, check IDs and starts, then fill up to the old length with INT3 after finishing the function symbol. Refuse any increase in length. Ordinary alignment padding and all original functions keep their places. Compare the linked symbols' addresses with base and the symbol sizes with the ordinary short-return build. The unmodified map writer must produce the base executable exactly.
* **Varied gaps** (`seeds`). As in [the register study](../wavefront-registers-closing-5620-2026-12-27#run-time), take 12 seeds and six interleaved pairs per seed. Use the placement-only series. The gap generator follows [#6075's formula](../wavefront-opt-6075-tested-joins-2026-12-26/scripts/vary.py). Each driver invocation starts a new function ordinal. Both arms use the same extra 0, 16, 32 or 48 bytes before a function. Skip extra padding with explicit alignment requests. Do not insert instructions into function bodies. Use link order 0 throughout. The goal is to see how much the result depends on the chosen placements.

```bash
d=$W/gaps
p=buster/compiler/opt
mkdir -p "$d/$p"
sed -e '/#include <buster\/compiler\/opt\/period.c>/a #include "place.h"' \
    -e 's/const uint32_t start = (eng->text_used + 15u) \& ~15u;/const uint32_t start = ((eng->text_used + 15u) \& ~15u) + trial_gap(eng);/' \
    -e '/wf_opt_codegen_append(cg, eng, fn, \&emit, relocs, r.reloc_count, start, r.bytes);/a\                trial_after(eng, fn->name_id, start, r.bytes);' \
    "src/$p/codegen.c" > "$d/$p/codegen.c"
observer left -I"$d" -I"$W/kit"
observer rght -I"$d" -I"$W/kit" -I"$W/fast/src"

placed_driver()
{
    local last=${!#}
    local map="$W/gaps/${last##*/}.map"
    if [[ $seed != 0 ]]; then
        BUSTER_TRIAL_SEED=$seed "$@"
    elif [[ $cc == left ]]; then
        BUSTER_TRIAL_SAVE=$map "$@"
    else
        BUSTER_TRIAL_USE=$map "$@"
    fi
}
locations()
{
    nm -S --radix=d "$1" | awk '$3~/^[Tt]$/{print $4,$1}' | sort
}
lengths()
{
    nm -S --radix=d "$1" | awk '$3~/^[Tt]$/{print $4,$2}' | sort
}
for seed in {0..12}; do
    for a in left rght; do
        if [[ $a == left ]]; then ref=base; prefix=b; else ref=fast; prefix=f; fi
        make_programs "$a" > "$W/checks/$a.$seed.build"
        (
            cd "$W"
            for b in mix1 lua main rad; do
                if [[ $seed == 0 ]]; then
                    for k in 0 1 2; do
                        file=suite/$a.$b.$k
                        if [[ $a == left ]]; then cmp "$file" "suite/base.$b.$k"; fi
                        cmp <(locations "suite/base.$b.$k") <(locations "$file")
                        cmp <(lengths "suite/$ref.$b.$k") <(lengths "$file")
                        if [[ $a == rght ]]; then cp "$file" "suite/fill.$b.$k"; fi
                    done
                else
                    file=suite/$a.$b.0
                    dest=$(printf 'suite/%s%03d.%s.0' "$prefix" "$seed" "$b")
                    cmp <(lengths "suite/$ref.$b.0") <(lengths "$file")
                    cp "$file" "$dest"
                fi
            done
        )
    done
done
(cd "$W"; sha256sum suite/{fill.*,[bf][0-9][0-9][0-9].*.0})
```

Copy only `suite/fill.*` and the 96 numbered programs from the final hash list to the 9700X suite. Use one lock for each comparison. As with the main run, every executable must agree with the Clang reference before timing.

```bash
compare_control()
{
    d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
    trap 'rmdir "$d" || true; observe >&2' EXIT
    ./trial "$1" "$2" "$3" "$4" "$d" mix1 arithmetic calls closures strings tables main rad
}
mkdir -p data/{fill,seeds}
for k in 0 1 2; do
    locked compare_control base fill "$k" 25 > "data/fill/fill.$k.tsv" 2> "data/fill/fill.$k.log"
done
for s in {001..012}; do
    locked compare_control "b$s" "f$s" 0 6 > "data/seeds/$s.tsv" 2> "data/seeds/$s.log"
done
```

For the 12 seeds, divide arm medians within each seed. Take the geometric mean of those 12 ratios. For the six-task entry first take the geometric mean for that seed over `mix1` and the five scripts. Bootstrap the 12 whole seeds 10,000 times to see how much the mean moves. This is a layout sensitivity check on those seeds only. Keep the 25-pair three-placement comparison for the guards.

## Moving only the Lua interpreter

**Prepared only.** The local address and answer checks passed. The native command below is a follow-up recipe. No samples for this control are included. After a run, copy the numbered TSV files to the working copy of `nudge/` and run `paired nudge` to create the summary.

The `tables` results from the 12 seeds prompted a narrower diagnostic. Use the two worst layouts for this script (3 and 5) and the two immediately preceding ones (2 and 4). Both compilers have enough padding before `luaV_execute` in all four layouts. [Change the gap generator](kit/nudge.patch) for this invocation of the compiler. Take 16 bytes out before the function and put them back after it. Compare each original executable with the corresponding seeded program, all 32 other objects with the originals, and the full list of sizes and addresses with the expected change. Compare the resulting interpreter body using the same normalized object check. See [the verified locations](nudge/locations.tsv).

In the original build directory with `observer`, `left` and `rght` from above, run the following.

```bash
d=$W/nudge
mkdir -p "$d"
patch -o "$d/place.h" "$R/kit/place.h" < "$R/kit/nudge.patch"
observer nleft -I"$d" -I"$W/gaps" -I"$W/kit"
observer nrght -I"$d" -I"$W/gaps" -I"$W/kit" -I"$W/fast/src"
(
cd "$W"
mkdir -p nudge/data
read -r -a names < kit/lua.order
src=()
libs=()
for u in "${names[@]}"; do
    src+=("$W/inputs/lua/src/$u.c")
    libs+=("$u.o")
done
printf 'seed\tbuild\tfunctions\texecute_start\texecute_length\n' > nudge/locations.tsv
for k in 2 3 4 5; do
    dir=$W/nudge/$k
    mkdir -p "$dir/suite" "$dir/lua" "$dir/obj"
    cp lua/tables.lua "$dir/lua"
    cp suite/c23x.lua.0 "$dir/suite"
    for a in base fast bpad fpad; do
        case "$a" in
            base) cc=left; ref=b00$k;;
            fast) cc=rght; ref=f00$k;;
            bpad) cc=nleft; ref=base;;
            fpad) cc=nrght; ref=fast;;
        esac
        obj=$dir/obj/$a
        mkdir -p "$obj"
        (
            cd "$obj"
            BUSTER_TRIAL_SEED="$k" "$W/$cc.opt" -O2 --opt-strict --opt-verify -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX "${src[@]}"
            clang -no-pie "${libs[@]}" -o "$dir/suite/$a.lua.0" -lm -ldl
            objdump -d -Mintel --disassemble=luaV_execute lvm.o | "$W/dispatch" lvm.o luaV_execute > "$dir/$a.dispatch"
            cmp "$dir/$a.dispatch" "$W/checks/base.dispatch"
        )
        f=$dir/suite/$a.lua.0
        nm --defined-only -S --radix=d "$f" | awk '$3~/^[Tt]$/{print $4,$1,$2}' | sort > "$dir/$a.addr"
        awk -v k="$k" -v a="$a" '$1=="luaV_execute"{pos=$2;size=$3;got++}
            END{if(got!=1||size!=23501)exit 1; printf "%d\t%s\t%d\t%d\t%d\n",k,a,NR,pos,size}' "$dir/$a.addr" >> nudge/locations.tsv
        if [[ $a == base || $a == fast ]]; then
            cmp "suite/$ref.lua.0" "$f"
        else
            for u in "${libs[@]}"; do
                if [[ $u != lvm.o ]]; then cmp "$dir/obj/$ref/$u" "$obj/$u"; fi
            done
            awk '$1=="luaV_execute"{$2=sprintf("%016d",$2-16)} {print}' "$dir/$ref.addr" |cmp - "$dir/$a.addr"
        fi
    done
done
cd nudge
sha256sum ?/suite/*.0 ?/lua/*.lua > programs.sha
cat locations.tsv
)
```

Use the four-arm runner with [the two Zen 5 retired branch misprediction events](kit/shift.patch). The 9700X's `perf list --details` describes 0xc3 as all branch misses and 0xca as mispredicted indirect branches (EX mispredicts only). The two other events are cycles and instructions. Count userspace only. Check the Clang answers in the build directory as well.

```bash
(
repo=$PWD
cd "$W/nudge"
patch -o shift.c "$W/kit/cache.c" < "$R/kit/shift.patch"
clang -std=gnu17 -O2 -Wall -Wextra -Werror -I"$repo/src" shift.c -lm -o shift
for k in 2 3 4 5; do
    (cd "$k"; t=$(mktemp -d); ../shift base fast 0 0 "$t" tables; rmdir "$t")
done
sha256sum shift >> programs.sha
sha256sum --quiet -c "$R/nudge/programs.sha"
)
```

On the 9700X, put [the listed files](nudge/programs.sha) and their manifest under `nudge/`. Use the same `locked` function and one hold per seed. The 28 rounds per seed use Williams order. The four builds are the original base and short rule, then their respective shifted copies (`bpad`, `fpad`).

```bash
shift_one()
{
    sha256sum --quiet -c programs.sha
    d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
    trap 'rmdir "$d" || true; observe >&2' EXIT
    cd "$1"
    ../shift base fast 0 28 "$d" tables
}
(
    cd nudge
    mkdir -p data
    for s in 2 3 4 5; do
        locked shift_one "$s" > "data/$s.tsv" 2> "data/$s.log"
        test "$(wc -l < "data/$s.tsv")" -eq 113
    done
)
```

## Visits to the short returns

Use the order-0 executables from the runtime build. This is a separate count on the build host with Debian 13's Valgrind 3.24.0. No time measurement is taken from it. [The observer](kit/hits.patch) repeats the short lookup in two modes. One keeps the base code and records both label offsets. The other performs each merge and requires the offsets to agree. Check both sets of objects and executable hashes against the uninstrumented builds. The names `dry` and `hot` here denote the two observer modes.

```bash
(
mkdir -p "$W/hits"
cp -R "$W/fast/src" "$W/hits/src"
patch -d "$W/hits" -p1 < "$R/kit/hits.patch"
read -r -a link < <(sed -n 's/^buster-opt link //p' src/buster/app/drivers.flags)
observer dry -I"$W/hits/src" -I"$W/kit" -DBUSTER_TAIL_DRY=1
observer hot -I"$W/hits/src" -I"$W/kit" -DBUSTER_TAIL_DRY=0
for arm in dry hot; do
    if [[ $arm == dry ]]; then ref=base; else ref=fast; fi
    for b in mix1 main lua rad; do
        make_programs "$arm" "$b" > "$W/checks/$arm-$b.build" 2> "$W/hits/$arm.$b.pairs" || { tail -10 "$W/hits/$arm.$b.pairs"; exit 1; }
        for k in 0 1 2; do cmp "$W/suite/$arm.$b.$k" "$W/suite/$ref.$b.$k"; done
        nm -nS --defined-only "$W/suite/$ref.$b.0" > "$W/hits/$ref.$b.nm"
        wc -l "$W/hits/$arm.$b.pairs"
    done
    (cd "$W/obj/$arm"; for obj in *.o lua/*.o; do cmp "$obj" "../$ref/$obj"; done)
done
)
```

Record the instruction addresses in each executable once. [The reader](kit/hits.c) matches each pair to a unique ELF symbol by name and size. It checks every pair's two block numbers and length, checks that the groups agree, excludes the inclusive cost after each `calls=` line and verifies both instruction totals. The [tables](hits) keep all selected addresses, including zeros, and each group's owner can appear in several rows. The summary counts an owner once. `overlap` is the sum of max(0, number of visited labels in a group − 1) before sharing. `hotter_sources` is the number of sources with more visits than their owner. `groups_with_changed_counts` counts differences between that group's total visits and the visits to its one address after sharing. `*_ir` counts instructions attributed to the executable, excluding shared libraries. `*_lines` counts distinct 64-byte regions with an executed instruction start there. `*_99` is the fewest such regions accounting for 99% of those instructions.

```bash
(
cd "$W"
mkdir -p hits/fast
profile()
{
    local t=$1 b=$2
    shift 2
    valgrind --tool=callgrind --dump-instr=yes --compress-pos=no --compress-strings=no \
        --callgrind-out-file="$out/$t.cg" "suite/$arm.$b.0" "$@" > "$out/$t.out" 2> "$out/$t.log"
}
for arm in base fast; do
    if [[ $arm == base ]]; then out=hits; else out=hits/fast; fi
    for t in arithmetic calls closures strings tables; do
        profile "$t" lua "lua/$t.lua"
        suite/c23x.lua.0 "lua/$t.lua" | cmp - "$out/$t.out"
    done
    d=$(mktemp -d /dev/shm/wf5763.XXXXXXXX)
    profile mix1 mix1 --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$d/test.db"
    profile main main --size 25 --verify --testset main
    grep 'Verification Hash' "$out/main.out"
    profile rad rad --rdi common/debug "--out:$d/test.rdi" --thread_count:1
    mv "$d"/* "$out/"
    rmdir "$d"
done
suite/c23x.rad.0 --rdi common/debug "--out:$W/hits/oracle.rdi" --thread_count:1
cd hits
cmp test.rdi oracle.rdi
cmp test.rdi fast/test.rdi
cmp test.db fast/test.db
clang -std=c17 -O2 -Wall -Wextra -Werror "$R/kit/hits.c" -o hits
mkdir -p extract
printf 'task\tsources\towners\tsources_used\towners_used\toverlap\tsource_visits\towner_visits\tmerged_visits\thotter_sources\tgroups_with_changed_counts\tbase_ir\tshort_ir\tbase_lines\tshort_lines\tbase_99\tshort_99\n' > "extract/summary.tsv"
for t in mix1 arithmetic calls closures strings tables main rad; do
    case "$t" in mix1|main|rad) b=$t;; *) b=lua;; esac
    ./hits "$t" "dry.$b.pairs" "hot.$b.pairs" "base.$b.nm" "fast.$b.nm" "base.$b.0" "fast.$b.0" "$t.cg" "fast/$t.cg" \
        > "extract/$t.tsv" 2>> "extract/summary.tsv" || { tail -2 "extract/summary.tsv";exit 1; }
done
cat "extract/summary.tsv"
)
```

The SQLite `main` digest matched in both runs. Callgrind reported a `brk` segment limit during that test. The programs finished and the sums matched the profile headers. `mix1` produced identical databases. The RAD output also agreed with Clang. Other runs can differ, particularly in Lua, which seeds its hash tables per process. Keep these profiles separate from the 9700X ratios.

To rule out every observed move into a less frequently used copy, reject a pair if any workload of that executable had more visits to the source than to the owner. Count surviving pairs, surviving pairs actually reached, and visits to those sources. This keeps the original owners and uses no profile to select new ones.

```bash
(
cd "$R/hits"
for b in mix1 main lua rad; do
    if [[ $b == lua ]]; then
        files=(arithmetic.tsv calls.tsv closures.tsv strings.tsv tables.tsv)
    else
        files=("$b.tsv")
    fi
    awk -v unit="$b" 'FNR>1 {
            k=$1 SUBSEP $2 SUBSEP $3
            if (k in pc && pc[k]!=$5) exit 1
            pc[k]=$5
            n[k]++
            visits[k]+=$8
            if ($8>$9) reject[k]=1
        }
        END {
            for(k in pc) {
                if(n[k]!=ARGC-1) exit 1
                if(!reject[k]) { keeps++; used+=(visits[k]!=0); hits+=visits[k] }
            }
            printf "%s\t%d\t%d\t%d\n",unit,keeps,used,hits
        }' "${files[@]}"
done
)
```

### Which indirect jumps execute?

For each interpreter, identify the unique indirect jump in `luaV_execute`. Count its visits in the same profiles as above. Independently sum every indirect jump and call via a register or memory in the main executable, including its PLT. Ignore the inclusive cost of callees. Exclude returns and code in shared libraries. All visits to this set of jumps [come from dispatch](hits/indirect.tsv). These counts cannot assign PMU misses to instruction addresses.

```bash
(
cd "$W"
printf 'build\ttask\tdispatch\tvisits\tindirect_jumps\tindirect_calls\n' > hits/indirect.tsv
for a in base fast; do
    f=suite/$a.lua.0
    pc=$(objdump -d -Mintel --no-show-raw-insn --disassemble=luaV_execute "$f" | awk '
        $2=="jmp" && $3!~/^[0-9a-f]+$/ {sub(/:$/,"",$1);print "0x"$1;n++} END{if(n!=1)exit 1}')
    objdump -d -Mintel --no-show-raw-insn "$f" | awk '
        ($2=="jmp"||$2=="call") && $3!~/^[0-9a-f]+$/ {
            if($3!~/^(r[a-z0-9]+|QWORD)$/) exit 1
            sub(/:$/,"",$1); print "0x"$1,$2
        }' > "hits/$a.targets"
    dir=hits
    if [[ $a == fast ]];then dir=hits/fast;fi
    for t in arithmetic calls closures strings tables; do
        awk -v a="$a" -v t="$t" -v pc="$pc" '
            NR==FNR {kind[$1]=$2; next}
            /^ob=/ {active=($0~("/"a"[.]lua[.]0$")); next}
            /^calls=/ {inclusive=1; next}
            /^totals:/ {total=$2; next}
            /^0x/ {
                if(!inclusive) {
                    seen+=$3
                    if(active && ($1 in kind)) {
                        sum[kind[$1]]+=$3
                        if($1==pc) count+=$3
                    }
                }
                inclusive=0
            }
            END {
                if(!total || seen!=total || count<1 || count>sum["jmp"] || kind[pc]!="jmp")exit 1
                OFS="\t"; print a,t,pc,count,sum["jmp"],sum["call"]+0
            }' "hits/$a.targets" "$dir/$t.cg" >> hits/indirect.tsv
    done
done
)
```

### Bytes on paths taken

To measure the actual code for the recorded visits, [read the two disassemblies](kit/bodies.c). Start at each observed label offset, including those with zero visits. Require contiguous instructions up to and including `RET`, no crossing jumps or padding, no overlapping copies, and equal lengths in bytes and instructions for every member of each group and the shared body. Count the owner once. The bytes are the bodies before sharing, even when the changed alignment or surrounding branches offset the saving elsewhere in the executable.

In [the totals](bodies/summary.tsv), `removed_bytes` includes all eliminated labels. `reached_bytes` counts those with a visit. `repeated_bytes` counts (visited copies − 1) × bytes for each group with any visits. This is how much duplicate return code actually ran. For `other_visits` leave out one most-visited copy per group, as though any layout and choice of owner were possible. `other_insns` multiplies those visits per group by the number of instructions in the body. These instructions still have to run after sharing. The calculation measures how often the non-leading copies are used.

```bash
(
d="$W/bodies"
mkdir -p "$d"
clang -std=c17 -O2 -Wall -Wextra -Werror "$R/kit/bodies.c" -o "$d/bodies"
for b in mix1 main lua rad; do
    for v in base fast; do objdump -dw -Mintel "$W/suite/$v.$b.0" > "$d/$v.$b.asm"; done
done
printf 'task\tremoved_bytes\treached_bytes\toverlap\trepeated_bytes\tother_visits\tother_insns\n' > "$d/summary.tsv"
for t in mix1 arithmetic calls closures strings tables main rad; do
    case "$t" in mix1|main|rad) b=$t;; *) b=lua;; esac
    "$d/bodies" "$t" "$R/hits/$t.tsv" "$d/base.$b.asm" "$d/fast.$b.asm" \
        > "$d/$t.tsv" 2>> "$d/summary.tsv" || { tail -2 "$d/summary.tsv";exit 1; }
done
paste <(cut -f1,6 "$R/hits/summary.tsv") <(cut -f1,4 "$d/summary.tsv") |
    awk '$1!=$3 || $2!=$4{exit 1} END{if(NR!=9)exit 1}'
cat "$d/summary.tsv"
)
```

## Recompute the tables from the record

The checked-in logs omit lock queue messages from other sessions. Rebuild `compiler` and `paired` as above, or use these commands from the base checkout with an empty scratch directory. The programs read the raw measurements and reject incomplete samples. The `paired` program writes tables in its working directory. Work in a copy. Use the same libc and math library for last-digit comparisons.

```bash
for name in compiler paired; do
    clang -std=gnu17 -O2 -Wall -Wextra -Werror -Isrc "$R/kit/$name.c" -lm -o "$W/$name"
done
d="$W/reports"
mkdir -p "$d"
cp -R "$R"/{compile,runtime,layout,cache,fill,seeds,nudge} "$d/"
(
    cd "$d"
    "$W/compiler" > cold.tsv
    cmp cold.tsv "$R/compile/summary.tsv"
    for test in runtime layout cache fill; do
        "$W/paired" "$test"
        for f in summary by-order; do cmp "$test/$f.tsv" "$R/$test/$f.tsv"; done
    done
    for test in runtime fill; do cmp "$test/geomean.tsv" "$R/$test/geomean.tsv"; done
    "$W/paired" seeds
    for f in summary by-seed; do cmp "seeds/$f.tsv" "$R/seeds/$f.tsv"; done
)
```

For [totals](census/totals.tsv), [individual functions](census/named.tsv), [bounds](census/limits.tsv) and [merge counts](bytes/merges.tsv), sum the diagnostic rows and compare with the tables. The checks include agreement of each function with the pairs listed for it.

```bash
(
cd "$R"
d="$W/reports"
mkdir -p "$d"
for f in census/totals census/named census/limits bytes/merges; do head -1 "$f.tsv" > "$d/${f##*/}.tsv"; done
for u in sqlite3 lvm raddbg; do
    for v in dump count; do
        awk -F'\t' -v v="$v" -v u="$u" -v d="$d" '
            BEGIN{OFS="\t"}
            $1=="pair" {
                if(NF!=20||$19<2||$19>$17||$19>$18||split($20,ops,",")!=$19) exit 1
                matches++; total+=$19; ret+=$6*$19; dispatch+=$16*$19
            }
            $1=="limit" {if(NF!=11) exit 1; for(i=3;i<=11;i++) b[i]+=$i; k++}
            $1=="fn" {
                if(NF!=25||$14!=matches||$15!=total||$16!=ret||$23!=dispatch) exit 1
                matches=total=ret=dispatch=0; n++
                for(i=3;i<=25;i++) a[i]+=$i
                if($2~/^(sqlite3VdbeExec|luaV_execute|yy_reduce|rd_frame)$/){
                    $1=v; print >> (d"/named.tsv")
                }
            }
            END {
                if(k!=n||!n||total!=0)exit 1
                printf "%s\t%s\t%d",v,u,n >> (d"/totals.tsv")
                for(i=3;i<=25;i++)printf "\t%d",a[i] >> (d"/totals.tsv")
                print "" >> (d"/totals.tsv")
                printf "%s\t%s",v,u >> (d"/limits.tsv")
                for(i=3;i<=11;i++)printf "\t%d",b[i] >> (d"/limits.tsv")
                print "" >> (d"/limits.tsv")
            }' "census/$v-$u.tsv"
    done
    for a in fast zero wide; do
        awk -F'\t' -v a="$a" -v u="$u" '
            $1!="merge" || NF!=13 || $3==$4 || $6<2 || $6>$7 || $6>$8 || ($13&&a!="wide") {exit 1}
            {r=$5==4294967295; n+=$6;ret+=r;nr+=r*$6;aliases+=$12;extra+=$13;loops+=($11>0);len[$6]++}
            END{OFS="\t"; print a,u,NR,n,ret,nr,aliases,extra,loops,len[2]+0,len[3]+0,len[4]+0}' \
            "bytes/$a-$u.tsv" >> "$d/merges.tsv"
    done
done
for f in census/totals census/named census/limits bytes/merges; do
    diff -u <(sort "$f.tsv") <(sort "$d/${f##*/}.tsv")
done
)
```

[The op table](bytes/emitted.tsv) sums the per-function rows, with one cross-check against the ELF symbols in [text.tsv](bytes/text.tsv).

```bash
(
cd "$R"
{
printf 'build\tunit\tfunctions\tbody\tops\tret\tjmp\tjcc\tjmp_ind\tcall_rel\tcall_ind\ttables\tentries\n'
for a in base fast zero wide; do
    for u in sqlite3 lvm raddbg; do
        awk -F'\t' -v a="$a" -v u="$u" 'NF!=11{exit 1}
            {for(i=2;i<=11;i++) sum[i]+=$i}
            END{printf "%s\t%s\t%d",a,u,NR;for(i=2;i<=11;i++)printf "\t%d",sum[i];print ""}' "bytes/emit/$a-$u.tsv"
    done
done
} > "$W/reports/emitted.tsv"
cmp "$W/reports/emitted.tsv" bytes/emitted.tsv
awk -F'\t' 'FNR==1{next}NR==FNR{b[$1,$2]=$6;fn[$1,$2]=$5;next}
 {if(b[$1,$2]!=$4||fn[$1,$2]!=$3)exit 1;n++}END{if(n!=12)exit 1}' bytes/text.tsv bytes/emitted.tsv
)
```
