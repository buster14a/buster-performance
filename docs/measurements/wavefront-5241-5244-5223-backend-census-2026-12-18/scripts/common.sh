#!/usr/bin/env bash
set -euo pipefail

export ROOT="$HOME/buster-fast-bench/census-5241-5244-5223-backend"
export SRC="$ROOT/src"
export BIN="$ROOT/bin"
export OUT="$ROOT/out"
export CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
export LUA_LIST="$ROOT/corpora/lua33.list"
export MUSL_LIST="$ROOT/corpora/musl1336.list"
export RAD_BUILD="$ROOT/corpora/rad/raddebugger/build"
export CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
export EXCLUSIVE="$HOME/buster-fast-bench/exclusive.sh"

export EXCLUSIVE_OWNER="agy-5241-5244-5223"
export EXCLUSIVE_TITLE="Wavefront #5241/#5244/#5223/#5304 9700X pre-build census"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5241"

mkdir -p "$BIN" "$OUT/locks"

# Run a single command under exclusive.sh, logging loadavg + top ps before/after inside the hold.
run_locked() {
    local tag="$1"
    shift
    local log_base="$OUT/locks/$tag"
    local cmd_script="$OUT/locks/${tag}.cmd.sh"
    {
        printf '#!/usr/bin/env bash\nset -euo pipefail\n'
        printf '{ echo "=== BEFORE $(date -Is) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12; } > %q\n' "${log_base}.host.txt"
        printf 'rc=0\n'
        printf '('
        printf ' %q' "$@"
        printf ' ) || rc=$?\n'
        printf '{ echo "=== AFTER $(date -Is) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12; } >> %q\n' "${log_base}.host.txt"
        printf 'exit "$rc"\n'
    } > "$cmd_script"
    chmod +x "$cmd_script"
    EXCLUSIVE_OWNER="$EXCLUSIVE_OWNER" \
    EXCLUSIVE_TITLE="$EXCLUSIVE_TITLE" \
    EXCLUSIVE_LINK="$EXCLUSIVE_LINK" \
    "$EXCLUSIVE" timeout -k 5 300 "$cmd_script" 2> >(tee "${log_base}.exclusive.stderr" >&2)
}

# Build buster-wf-cc for a given source dir, output dir, extra cflags, and placements {0,1040,2096}
build_wf_cc_variant() {
    local src_dir="$1"
    local out_dir="$2"
    local extra_flags="$3"
    local do_placements="${4:-1}"
    mkdir -p "$out_dir"
    # shellcheck disable=SC2086
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$src_dir/src" $extra_flags \
        -c "$src_dir/tools/wavefront/wf_cc.c" -o "$out_dir/wf_cc.o"
    if [ "$do_placements" = "1" ]; then
        for pad in 0 1040 2096; do
            "$CLANG" -O2 -c -DWF_PAD_BYTES="$pad" "$src_dir/tools/wavefront/wf_pad.c" -o "$out_dir/pad_${pad}.o"
            "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
                "$out_dir/pad_${pad}.o" "$out_dir/wf_cc.o" -o "$out_dir/buster-wf-cc-p${pad}"
            nm -nS "$out_dir/buster-wf-cc-p${pad}" | grep -E " (wf_structure_tile|wf_lower_function|wf_encode_flush|wf_member_lookup|wf_inl_store_body|wf_emit_referenced_inlines_cold|wf_compile_memory)$" \
                > "$out_dir/nm_p${pad}.txt" || true
        done
    else
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
            "$out_dir/wf_cc.o" -o "$out_dir/buster-wf-cc"
    fi
}

build_wf_driver_variant() {
    local src_dir="$1"
    local out_bin="$2"
    local extra_flags="$3"
    mkdir -p "$(dirname "$out_bin")"
    # shellcheck disable=SC2086
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$src_dir/src" $extra_flags \
        "$src_dir/tools/wavefront/wf_driver.c" -o "$out_bin" -lm
}

# Corpus invocation helpers: prints exact command for a given binary, corpus, and out_dir
# Supported corpora: sqlite3, shell, lua33, musl1336, radbin, lnk, raddbg
RAD_FLAGS=(
    -c -w -O0 -g -mcx16
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local
    -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)

MUSL_FLAGS=(
    -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$CORPUS/libc/musl/arch/x86_64"
    "-I$CORPUS/libc/musl/arch/generic"
    "-I$CORPUS/musl-generated/obj/src/internal"
    "-I$CORPUS/libc/musl/src/include"
    "-I$CORPUS/libc/musl/src/internal"
    "-I$CORPUS/musl-generated/obj/include"
    "-I$CORPUS/libc/musl/include"
    -c
)

LUA_FLAGS=( -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c )

compile_corpus_one() {
    local bin="$1"
    local corpus="$2"
    local outdir="$3"
    mkdir -p "$outdir"
    case "$corpus" in
        sqlite3)
            taskset -c 2 "$bin" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$outdir/sqlite3.o"
            ;;
        shell)
            taskset -c 2 "$bin" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o "$outdir/shell.o"
            ;;
        lua33)
            mapfile -t files < "$LUA_LIST"
            (cd "$outdir" && taskset -c 2 "$bin" "${LUA_FLAGS[@]}" "${files[@]}")
            ;;
        musl1336)
            mapfile -t files < "$MUSL_LIST"
            (cd "$outdir" && taskset -c 2 "$bin" "${MUSL_FLAGS[@]}" "${files[@]}")
            ;;
        radbin)
            (cd "$RAD_BUILD" && taskset -c 2 "$bin" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$outdir/radbin.o")
            ;;
        lnk)
            (cd "$RAD_BUILD" && taskset -c 2 "$bin" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$outdir/lnk.o")
            ;;
        raddbg)
            (cd "$RAD_BUILD" && taskset -c 2 "$bin" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$outdir/raddbg.o")
            ;;
        *)
            echo "Unknown corpus: $corpus" >&2
            return 1
            ;;
    esac
}

verify_o_parity_all7() {
    local ref_bin="$1"
    local cand_bin="$2"
    local tag="$3"
    local tmp="/dev/shm/wf_parity_${tag}_$$"
    mkdir -p "$tmp/ref" "$tmp/cand"
    local ok=1
    for c in sqlite3 shell lua33 musl1336 radbin raddbg; do
        mkdir -p "$tmp/ref/$c" "$tmp/cand/$c"
        compile_corpus_one "$ref_bin" "$c" "$tmp/ref/$c"
        compile_corpus_one "$cand_bin" "$c" "$tmp/cand/$c"
        (cd "$tmp/ref/$c" && find . -name '*.o' -type f | LC_ALL=C sort | xargs sha256sum) > "$tmp/ref_${c}.sha256"
        (cd "$tmp/cand/$c" && find . -name '*.o' -type f | LC_ALL=C sort | xargs sha256sum) > "$tmp/cand_${c}.sha256"
        if ! diff -u "$tmp/ref_${c}.sha256" "$tmp/cand_${c}.sha256"; then
            echo "PARITY FAIL on $c ($tag)" >&2
            ok=0
        else
            local nfiles
            nfiles=$(wc -l < "$tmp/ref_${c}.sha256")
            echo "PARITY OK $tag $c ($nfiles .o files)"
        fi
    done
    # lnk uses __TIME__, so retry up to 3 times if second boundary ticked between ref and cand
    local lnk_ok=0
    for try in 1 2 3; do
        rm -rf "$tmp/ref/lnk" "$tmp/cand/lnk"
        mkdir -p "$tmp/ref/lnk" "$tmp/cand/lnk"
        # Wait until start of next second if close to boundary
        python3 -c 'import time; f=time.time()%1.0; time.sleep(1.02-f) if f>0.70 else None'
        compile_corpus_one "$ref_bin" lnk "$tmp/ref/lnk"
        compile_corpus_one "$cand_bin" lnk "$tmp/cand/lnk"
        local h1 h2
        h1=$(sha256sum "$tmp/ref/lnk/lnk.o" | awk '{print $1}')
        h2=$(sha256sum "$tmp/cand/lnk/lnk.o" | awk '{print $1}')
        if [ "$h1" = "$h2" ]; then
            echo "PARITY OK $tag lnk (1 .o file, sha256=$h1, try=$try)"
            lnk_ok=1
            break
        fi
    done
    if [ "$lnk_ok" != "1" ]; then
        echo "PARITY FAIL on lnk ($tag)" >&2
        ok=0
    fi
    rm -rf "$tmp"
    [ "$ok" = "1" ]
}
