#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Validate qualification outputs outside the timed interval and record which TUs produce usable objects.
#   validate.sh ROOT QUALBASE
set -euo pipefail
root=${1:?usage: validate.sh ROOT QUALBASE}
base=${2:?usage: validate.sh ROOT QUALBASE}
here=$(cd -- "$(dirname -- "$0")" && pwd -P)
corpus=${CORPUS:-$root/inputs/corpus}
rad=${RAD_SRC:-$root/inputs/raddebugger}
lua_src=${LUA_SRC:-$root/inputs/lua/src}
ctest=${CTEST_SRC:-$root/inputs/c-testsuite/tests/single-exec}
status=$base/qual-status.tsv
test -f "$status"
outdir=$base/validation
mkdir -p "$outdir/validated" "$outdir/logs" "$outdir/rad"
elfcheck=$outdir/elfcheck
if [ ! -x "$elfcheck" ]; then
    clang -std=c17 -O2 -Wall -Wextra -Werror "$here/elfcheck.c" -o "$elfcheck"
fi
result=$outdir/validation.tsv
printf 'row\tcompiler\tkind\tcompiled\tchecked\tusable\tstatus\tdetail\n' > "$result"

field_of()
{
    local file=$1 key=$2 column=$3
    awk -F '\t' -v key="$key" -v column="$column" 'NR > 1 && $1 == key { print $column; exit }' "$file"
}

clang_bin=/usr/bin/clang
gcc_bin=/usr/bin/gcc

compiler_runtime()
{
    local compiler=$1
    if [ "$compiler" = tcc ]; then
        printf '%s\n' "$root/tcc/lib/tcc/libtcc1.a"
    fi
}

link_run_ctest()
{
    local row=$1 compiler=$2 out=$3 src=$4 base_name expected exe err_log run_log runtime
    base_name=$(basename "$src" .c)
    exe=$outdir/ctest.$compiler.$base_name.exe
    expected=$src.expected
    err_log=$outdir/logs/ctest.$compiler.$base_name.log
    run_log=$outdir/logs/ctest.$compiler.$base_name.out
    runtime=$(compiler_runtime "$compiler")
    if [ ! -s "$out/$base_name.o" ]; then
        return 1
    fi
    if ! $clang_bin -no-pie -Wl,--no-eh-frame-hdr "$out/$base_name.o" ${runtime:+"$runtime"} -lm -o "$exe" > "$err_log" 2>&1 < /dev/null; then
        return 1
    fi
    set +e
    timeout -k 1s 10s "$exe" > "$run_log" 2>> "$err_log" < /dev/null
    local rc=$?
    set -e
    if [ "$rc" -ne 0 ] || ! cmp -s "$run_log" "$expected"; then
        return 1
    fi
    rm -f "$exe"
    return 0
}

validate_rad()
{
    local compiler=$1
    local out=$base/out
    local b3=()
    local names=(sse2 sse41 avx2 avx512)
    local targets=(raddbg raddbg_server radbin lnk metagen)
    local sources=(
        "$rad/src/raddbg/raddbg_main.c"
        "$rad/src/raddbg_server/raddbg_server_main.c"
        "$rad/src/radbin/radbin_main.c"
        "$rad/src/linker/lnk.c"
        "$rad/src/metagen/metagen_main.c")
    local units=(
        "$rad/src/raddbg/raddbg_main.c"
        "$rad/src/raddbg_server/raddbg_server_main.c"
        "$rad/src/radbin/radbin_main.c"
        "$rad/src/linker/lnk.c"
        "$rad/src/metagen/metagen_main.c")
    for name in "${names[@]}"; do
        local obj=$outdir/rad/blake3_$name.o
        if [ ! -s "$obj" ]; then
            $clang_bin -c "$rad/src/third_party/blake3/blake3_${name}_x86-64_unix.S" -o "$obj" >> "$outdir/logs/rad-b3.log" 2>&1 || true
        fi
        b3+=("$obj")
    done
    local checked=0 usable=0
    for idx in 0 1 2 3 4; do
        local target=${targets[$idx]}
        local source=${sources[$idx]}
        local object=$out/$target/$compiler/single/$(basename "$source" .c).o
        local log=$outdir/logs/rad.$compiler.$target.log
        if [ ! -s "$object" ]; then
            continue
        fi
        checked=$((checked + 1))
        local exe=$outdir/rad.$compiler.$target.exe
        local runtime
        runtime=$(compiler_runtime "$compiler")
        local link_args=(-no-pie -Wl,--no-eh-frame-hdr "$object" ${runtime:+"$runtime"} "${b3[@]}" -Wl,--start-group -latomic -Wl,--end-group -lpthread -lm -lrt -ldl)
        if [ "$idx" -eq 0 ]; then
            link_args+=(-lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)
        fi
        if $clang_bin "${link_args[@]}" -o "$exe" > "$log" 2>&1; then
            usable=$((usable + 1))
        fi
    done
    detail="five RAD objects linked with clang driver; see logs"
    if [ "$checked" -eq 5 ] && [ "$usable" -eq 5 ] && [ -x "$outdir/rad.clang.metagen.exe" ] &&
       [ "$compiler" != clang ] && [ "$compiler" != clang-control ]; then
        refdir=$(mktemp -d /dev/shm/radmeta-ref.XXXXXX)
        canddir=$(mktemp -d /dev/shm/radmeta-cand.XXXXXX)
        ref_ok=false
        cand_ok=false
        mkdir -p "$refdir/build" "$canddir/build"
        cp -a "$rad/src" "$refdir/src"
        cp -a "$rad/src" "$canddir/src"
        find "$refdir/src" "$canddir/src" -type d -name generated -prune -exec rm -rf {} + 2>/dev/null || true
        cp "$outdir/rad.clang.metagen.exe" "$refdir/build/metagen"
        cp "$outdir/rad.$compiler.metagen.exe" "$canddir/build/metagen"
        if (cd "$refdir/build" && HOME="$refdir" timeout -k 1s 30s ./metagen >/dev/null 2>&1); then
            ref_ok=true
        fi
        if (cd "$canddir/build" && HOME="$canddir" timeout -k 1s 30s ./metagen >/dev/null 2>&1) &&
           [ "$ref_ok" = true ] && diff -rq "$canddir/src" "$refdir/src" > "$outdir/logs/rad.$compiler.metagen.diff" 2>&1; then
            cand_ok=true
        fi
        if [ "$cand_ok" = true ]; then
            detail="five RAD objects linked with clang driver; metagen regeneration matches clang -O0"
        else
            detail="five RAD objects linked; metagen smoke FAILED (ref=$ref_ok cand=$cand_ok)"
            usable=0
        fi
        rm -rf "$refdir" "$canddir"
    fi
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
        rad "$compiler" unity 5 "$checked" "$usable" \
        "$([ "$checked" -eq 5 ] && [ "$usable" -eq 5 ] && echo pass || echo fail)" \
        "$detail" >> "$result"
}

# The five RAD rows are validated together once per compiler, clang first as the metagen reference.
for compiler in clang clang-control gcc buster tcc cuik lance; do
    if [ -f "$base/out/raddbg/$compiler/single/raddbg_main.o" ] || [ -f "$base/out/radbin/$compiler/single/radbin_main.o" ]; then
        validate_rad "$compiler"
    else
        printf 'rad\t%s\tunity\t5\t0\t0\tunsupported\tno RAD object compiled\n' "$compiler" >> "$result"
    fi
done

while IFS=$'\t' read -r group row compiler mode tu_total tu_run tu_ok cell_status ok_list; do
    [ -n "${row:-}" ] || continue
    if [ "$row" = row ]; then
        continue
    fi
    case $row in
        raddbg|raddbg_server|radbin|lnk|metagen) continue ;;
    esac
    if [ "$cell_status" = failed ] || [ "$tu_ok" -eq 0 ]; then
        printf '%s\t%s\t%s\t%s\t%s\t0\tunsupported\tsee %s\n' \
            "$row" "$compiler" "$mode" "$tu_total" "$tu_ok" "$base/failures/$row.$compiler.$mode.txt" >> "$result"
        continue
    fi
    if [ "$row" = ctest220 ]; then
        if [ "$mode" = batch ]; then
            printf '%s\t%s\t%s\t%s\t0\t0\tskipped\tfresh objects validated\n' "$row" "$compiler" "$mode" "$tu_ok" >> "$result"
            continue
        fi
        ok_valid=$outdir/validated/$row.$compiler.$mode.list
        : > "$ok_valid"
        checked=0
        usable=0
        while IFS= read -r src; do
            checked=$((checked + 1))
            if link_run_ctest "$row" "$compiler" "$base/out/ctest220/$compiler/$mode" "$src"; then
                usable=$((usable + 1))
                printf '%s\n' "$src" >> "$ok_valid"
            fi
        done < "$ok_list"
        detail="linked with clang -no-pie and ran; stdout compared to .expected"
        vstatus=partial
        if [ "$usable" -eq "$tu_total" ] && [ "$mode" != batch ]; then vstatus=pass; fi
        if [ "$mode" = batch ]; then
            vstatus=$([ "$usable" -eq "$tu_total" ] && echo pass || echo partial)
        fi
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$row" "$compiler" "$mode" "$tu_ok" "$checked" "$usable" "$vstatus" "$detail" >> "$result"
        continue
    fi
    if [ "$row" = lua33 ]; then
        object_count=$(find "$base/out/lua33/$compiler/$mode" -maxdepth 1 -name '*.o' -size +0 | wc -l)
        if [ "$mode" = batch ]; then
            vstatus=skipped
            detail="batch compile checked separately; fresh objects validated"
            printf '%s\t%s\t%s\t%s\t0\t0\t%s\t%s\n' "$row" "$compiler" "$mode" "$tu_ok" "$vstatus" "$detail" >> "$result"
            continue
        fi
        if [ "$object_count" -ne 33 ]; then
            printf '%s\t%s\t%s\t%s\t%s\t0\tpartial\tpartial objects: %s; full Lua executable not linkable\n' \
                "$row" "$compiler" "$mode" "$tu_ok" "$object_count" >> "$result"
            continue
        fi
        exe=$outdir/logs/lua.$compiler.exe
        log=$outdir/logs/lua.$compiler.log
        ref=$outdir/logs/lua.ref.exe
        if [ ! -x "$ref" ]; then
            ref_objs=()
            for src in $(sed -n '1,33p' "$root/work/manifests/lua33.list"); do
                name=$(basename "$src" .c)
                ref_obj=$outdir/logs/lua.ref.$name.o
                if [ ! -s "$ref_obj" ]; then
                    $clang_bin -O0 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$src" -o "$ref_obj" >/dev/null 2>&1 || true
                fi
                ref_objs+=("$ref_obj")
            done
            $clang_bin -no-pie -Wl,--no-eh-frame-hdr "${ref_objs[@]}" -lm -ldl -o "$ref" >/dev/null 2>&1 || true
        fi
        objs=()
        while IFS= read -r src; do
            objs+=("$base/out/lua33/$compiler/fresh/$(basename "$src" .c).o")
        done < "$root/work/manifests/lua33.list"
        runtime=$(compiler_runtime "$compiler")
        if $clang_bin -no-pie -Wl,--no-eh-frame-hdr "${objs[@]}" ${runtime:+"$runtime"} -lm -ldl -o "$exe" > "$log" 2>&1; then
            scripts=(arithmetic calls closures strings tables)
            usable=0
            for script in "${scripts[@]}"; do
                script_file=${LUA_SCRIPTS:-$here/lua-scripts}/$script.lua
                if timeout -k 1s 30s "$exe" "$script_file" > "$outdir/logs/lua.$compiler.$script.out" 2>> "$log" &&
                   timeout -k 1s 30s "$ref" "$script_file" > "$outdir/logs/lua.ref.$script.out" 2>> "$log" &&
                   cmp -s "$outdir/logs/lua.$compiler.$script.out" "$outdir/logs/lua.ref.$script.out"; then
                    usable=$((usable + 1))
                fi
            done
            vstatus=$([ "$usable" -eq 5 ] && echo pass || echo fail)
            printf '%s\t%s\t%s\t%s\t5\t%s\t%s\t%s\n' "$row" "$compiler" "$mode" "$tu_ok" "$usable" "$vstatus" "linked 33 objects; 5 scripts vs clang -O0 reference" >> "$result"
        else
            printf '%s\t%s\t%s\t%s\t%s\t0\tfail\tlink failed; see %s\n' "$row" "$compiler" "$mode" "$tu_ok" "$object_count" "$log" >> "$result"
        fi
        continue
    fi
    if [ "$row" = sqlite3 ]; then
        object=$base/out/sqlite3/$compiler/$mode/sqlite3.o
        probe_src=$here/sqlite-query.c
        probe_obj=$outdir/logs/sqlite-query.$compiler.o
        probe_exe=$outdir/logs/sqlite-query.$compiler.exe
        log=$outdir/logs/sqlite3.$compiler.log
        runtime=$(compiler_runtime "$compiler")
        vstatus=fail
        detail="link+build query probe"
        if [ -s "$object" ] &&
           $clang_bin -O0 -I"$corpus/sqlite" -c "$probe_src" -o "$probe_obj" >> "$log" 2>&1 &&
           $clang_bin -no-pie -Wl,--no-eh-frame-hdr "$probe_obj" "$object" ${runtime:+"$runtime"} -lm -o "$probe_exe" >> "$log" 2>&1 &&
           timeout -k 1s 10s "$probe_exe" >> "$log" 2>&1; then
            vstatus=pass
        fi
        printf '%s\t%s\t%s\t%s\t1\t%s\t%s\t%s\n' "$row" "$compiler" "$mode" "$tu_ok" "$([ "$vstatus" = pass ] && echo 1 || echo 0)" "$vstatus" "$detail" >> "$result"
        continue
    fi
    if [ "$row" = shell ]; then
        shell_obj=$base/out/shell/$compiler/$mode/shell.o
        sqlite_obj=$base/out/sqlite3/$compiler/$mode/sqlite3.o
        exe=$outdir/logs/shell.$compiler.exe
        log=$outdir/logs/shell.$compiler.log
        query=$outdir/logs/shell.$compiler.query
        runtime=$(compiler_runtime "$compiler")
        vstatus=fail
        detail="link shell.o+sqlite3.o with clang, run sqlite query"
        if [ -s "$shell_obj" ] && [ -s "$sqlite_obj" ] &&
           $clang_bin -no-pie -Wl,--no-eh-frame-hdr "$shell_obj" "$sqlite_obj" ${runtime:+"$runtime"} -lm -o "$exe" >> "$log" 2>&1 &&
           timeout -k 1s 10s "$exe" -batch -noinit :memory: 'select 6*7, sqlite_version();' > "$query" 2>> "$log" &&
           printf '42|3.53.2\n' | cmp -s - "$query"; then
            vstatus=pass
        fi
        printf '%s\t%s\t%s\t%s\t1\t%s\t%s\t%s\n' "$row" "$compiler" "$mode" "$tu_ok" "$([ "$vstatus" = pass ] && echo 1 || echo 0)" "$vstatus" "$detail" >> "$result"
        continue
    fi
    if [ "$row" = musl1336 ]; then
        if [ "$mode" = batch ]; then
            printf '%s\t%s\t%s\t%s\t0\t0\tskipped\tfresh objects validated\n' "$row" "$compiler" "$mode" "$tu_ok" >> "$result"
            continue
        fi
        object_list=$outdir/logs/musl.$compiler.fresh.objects
        : > "$object_list"
        while IFS= read -r src; do
            printf '%s\n' "$base/out/musl1336/$compiler/fresh/$(basename "$src" .c).o" >> "$object_list"
        done < "$ok_list"
        read -r listed nonempty elf_ok total_bytes < <("$elfcheck" "$object_list")
        count=$nonempty
        # Run set: strverscmp, crypt_sha256, bsearch objects linked with clang and run.
        run_ok=0
        run_detail="run set unavailable"
        svc=$base/out/musl1336/$compiler/fresh/strverscmp.o
        sha=$base/out/musl1336/$compiler/fresh/crypt_sha256.o
        bsr=$base/out/musl1336/$compiler/fresh/bsearch.o
        driver=$outdir/logs/musl_run.o
        if [ ! -s "$driver" ]; then
            $clang_bin -O0 -c "$here/musl_run.c" -o "$driver" >/dev/null 2>&1 || true
        fi
        if [ -s "$svc" ] && [ -s "$sha" ] && [ -s "$bsr" ]; then
            exe=$outdir/logs/musl.$compiler.exe
            ref=$outdir/logs/musl.ref.exe
            log=$outdir/logs/musl.$compiler.log
            if [ ! -x "$ref" ]; then
                ref_objs=()
                for src in "$corpus/libc/musl/src/string/strverscmp.c" "$corpus/libc/musl/src/crypt/crypt_sha256.c" "$corpus/libc/musl/src/stdlib/bsearch.c"; do
                    name=$(basename "$src" .c)
                    ro=$outdir/logs/musl.ref.$name.o
                    if [ ! -s "$ro" ]; then
                        $clang_bin -O0 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
                            -I"$corpus/libc/musl/arch/x86_64" -I"$corpus/libc/musl/arch/generic" \
                            -I"$corpus/musl-generated/obj/src/internal" -I"$corpus/libc/musl/src/include" \
                            -I"$corpus/libc/musl/src/internal" -I"$corpus/musl-generated/obj/include" \
                            -I"$corpus/libc/musl/include" -c "$src" -o "$ro" >/dev/null 2>&1 || true
                    fi
                    ref_objs+=("$ro")
                done
                $clang_bin -no-pie -Wl,--no-eh-frame-hdr "$driver" "${ref_objs[@]}" -o "$ref" >/dev/null 2>&1 || true
            fi
            runtime=$(compiler_runtime "$compiler")
            if $clang_bin -no-pie -Wl,--no-eh-frame-hdr "$driver" "$svc" "$sha" "$bsr" ${runtime:+"$runtime"} -o "$exe" > "$log" 2>&1 &&
               timeout -k 1s 10s "$exe" > "$outdir/logs/musl.$compiler.out" 2>> "$log" &&
               timeout -k 1s 10s "$ref" > "$outdir/logs/musl.ref.out" 2>> "$log" &&
               cmp -s "$outdir/logs/musl.$compiler.out" "$outdir/logs/musl.ref.out"; then
                run_ok=1
                run_detail="ELF checks and 3-unit run set pass"
            else
                run_detail="run set mismatch; see logs"
            fi
        fi
        vstatus=partial
        if [ "$elf_ok" -eq "$tu_total" ] && [ "$run_ok" -eq 1 ]; then vstatus=pass; fi
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$row" "$compiler" "$mode" "$tu_ok" "$count" "$elf_ok" "$vstatus" "$run_detail; objects $total_bytes bytes" >> "$result"
        continue
    fi
done < "$status"
cat "$result"
