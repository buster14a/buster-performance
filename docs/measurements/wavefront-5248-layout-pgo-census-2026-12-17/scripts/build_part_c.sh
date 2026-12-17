#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
source "$WORK/scripts/corpora.sh"

mkdir -p "$WORK/pgo" "$WORK/obj/pgo_shim/buster/compiler" "$RAW/part_c" "$RAW/locks"

OUT="/dev/shm/wf_5248_pgo_train_$$"
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

# Zero-edit header shim so BOTH -fprofile-generate and -fprofile-use compile the EXACT SAME
# path ($SRC/tools/wavefront/wf_cc.c), guaranteeing 100% static-function IRPGO key matching!
cat > "$WORK/obj/pgo_shim/buster/compiler/c_wavefront_sys.h" <<'H'
#include_next "buster/compiler/c_wavefront_sys.h"
#undef _exit
#define _exit(code) exit(code)
H

# 1. Build IRPGO-instrumented training binary compiling $SRC/tools/wavefront/wf_cc.c directly
run_locked "Part C build IRPGO-gen (exact path match)" "$RAW/locks/part_c_build_gen.log" bash -c '
    set -euo pipefail
    source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
        -fprofile-generate \
        -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info \
        -I"$WORK/obj/pgo_shim" -I"$SRC/src" "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_pgo_gen"
    ls -la "$BIN/wf_cc_pgo_gen"
'

# 2. Train IRPGO on sqlite3 + Lua 33 + radbin (strictly disjoint from held-out raddbg, lnk, musl, shell, stdio_med!)
run_locked "Part C train IRPGO (sqlite3 + Lua33 + radbin)" "$RAW/locks/part_c_train.log" bash -c '
    set -euo pipefail
    source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
    source "$WORK/scripts/corpora.sh"
    OUT="$1"
    rm -rf "$WORK/pgo/raw" "$WORK/pgo/train_self.profdata"
    mkdir -p "$WORK/pgo/raw"

    for c in sqlite lua radbin; do
        d="$OUT/train_$c"
        corpus_setup "$c" "$d"
        (cd "$d" && LLVM_PROFILE_FILE="$WORK/pgo/raw/${c}_%p.profraw" taskset -c 2 "$BIN/wf_cc_pgo_gen" "${C_ARGS[@]}")
    done

    ls -la "$WORK/pgo/raw"/*.profraw > "$RAW/part_c/profraw_sizes.txt"
    for f in "$WORK/pgo/raw"/*.profraw; do
        sz=$(stat -c %s "$f")
        if [ "$sz" -le 0 ]; then
            echo "FATAL: empty profraw $f" >&2
            exit 1
        fi
    done

    "$LLVM_PROFDATA" merge -o "$WORK/pgo/train_self.profdata" "$WORK/pgo/raw"/*.profraw
    "$LLVM_PROFDATA" show --topn=25 "$WORK/pgo/train_self.profdata" > "$RAW/part_c/profdata_summary.txt"
' _ "$OUT"

# 3. Build IRPGO production binaries (3 placements) + IRPGO+BBSplit (3 placements) + pgo_huge_text
run_locked "Part C build IRPGO + BBSplit + Huge-Text (matched profile)" "$RAW/locks/part_c_build_use.log" bash -c '
    set -euo pipefail
    source "$HOME/buster-fast-bench/census-5248-layout-pgo/scripts/env.sh"
    CFLAGS=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src")
    LDFLAGS=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)

    # 3a. Pure IRPGO (-fprofile-use) — log PGO diagnostic remarks to verify 100% static-function matching!
    "$CLANG" "${CFLAGS[@]}" -fprofile-use="$WORK/pgo/train_self.profdata" -Wno-backend-plugin \
        -Rpass=pgo-instr-use \
        -c "$SRC/tools/wavefront/wf_cc.c" -o "$WORK/obj/wf_cc_pgo.o" \
        2> "$RAW/part_c/pgo_apply_remarks.txt"
    for pad in 0 1040 2096; do
        "$CLANG" "${LDFLAGS[@]}" "$WORK/obj/pad_${pad}.o" "$WORK/obj/wf_cc_pgo.o" -o "$BIN/buster-wf-cc-pgo-p${pad}"
    done

    # 3b. IRPGO + LLVM machine basic-block splitting (-fsplit-machine-functions)
    "$CLANG" "${CFLAGS[@]}" -fprofile-use="$WORK/pgo/train_self.profdata" -Wno-backend-plugin \
        -fsplit-machine-functions \
        -c "$SRC/tools/wavefront/wf_cc.c" -o "$WORK/obj/wf_cc_pgo_split.o"
    for pad in 0 1040 2096; do
        "$CLANG" "${LDFLAGS[@]}" "$WORK/obj/pad_${pad}.o" "$WORK/obj/wf_cc_pgo_split.o" -o "$BIN/buster-wf-cc-pgosplit-p${pad}"
    done

    # 3c. pgo_huge_text: same wf_cc_pgo.o linked with 2 MiB max-page-size + separate-code + 2 MiB RX tail pad
    "$CLANG" "${LDFLAGS[@]}" -Wl,-z,max-page-size=0x200000 -Wl,-z,separate-code \
        "$WORK/obj/pad_0.o" "$WORK/obj/wf_cc_pgo.o" "$WORK/obj/pad_2m_tail.o" \
        -o "$BIN/buster-wf-cc-pgo-huge"

    sync "$BIN/buster-wf-cc-pgo-huge"

    readelf -lW "$BIN/buster-wf-cc-pgo-p0" > "$RAW/part_c/pgo_p0_phdr.txt"
    readelf -lW "$BIN/buster-wf-cc-pgo-huge" > "$RAW/part_c/pgo_huge_phdr.txt"
    readelf -SW "$WORK/obj/wf_cc_pgo.o" > "$RAW/part_c/wf_cc_pgo_o_shdr.txt"
    readelf -SW "$WORK/obj/wf_cc_pgo_split.o" > "$RAW/part_c/wf_cc_pgo_split_o_shdr.txt"
    for pad in 0 1040 2096; do
        nm -nS "$BIN/buster-wf-cc-pgo-p${pad}" > "$RAW/part_c/pgo_p${pad}_nm.txt"
        nm -nS "$BIN/buster-wf-cc-pgosplit-p${pad}" > "$RAW/part_c/pgosplit_p${pad}_nm.txt"
    done
    nm -nS "$BIN/buster-wf-cc-pgo-huge" > "$RAW/part_c/pgo_huge_nm.txt"
'
echo "=== profdata_summary (first 15) ==="
head -n 15 "$RAW/part_c/profdata_summary.txt"
echo "=== pgo_apply_remarks count ==="
wc -l "$RAW/part_c/pgo_apply_remarks.txt"
head -n 15 "$RAW/part_c/pgo_apply_remarks.txt"
echo "=== wf_cc_pgo_o_shdr (.text*) ==="
grep -E "Name|\.text" "$RAW/part_c/wf_cc_pgo_o_shdr.txt"
echo "=== wf_cc_pgo_split_o_shdr split sections count ==="
grep -c "\.text\.split\." "$RAW/part_c/wf_cc_pgo_split_o_shdr.txt" || true
grep -E "Name|\.text\.(wf_|hot\.|unlikely|split)" "$RAW/part_c/wf_cc_pgo_split_o_shdr.txt" | head -n 45
