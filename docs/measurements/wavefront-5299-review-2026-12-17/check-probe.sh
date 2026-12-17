#!/usr/bin/env bash
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
export TZ=UTC
cp -R focus passive
sed -i '/const WfMacro\* const m = wf_pp_get_macro(eng, mid);/{15800,15910s/wf_pp_get_macro(eng, mid)/\&eng->macros[mid]/;};s/wf_pp_get_macro(eng, other)->mac_kind/eng->macros[other].mac_kind/' passive/src/buster/compiler/c_wavefront_pp.c
sed -i '/const WfMacro\* const m = \&eng->macros\[mid\];/ {15800,15910a\        focus.lazy += m->mac_kind == WF_MAC_LAZY;
}' passive/src/buster/compiler/c_wavefront_pp.c
sed -i '/unsigned long long slow;/a\    unsigned long long lazy;
 /fprintf(stderr, " slow=/a\    fprintf(stderr, " lazy=%llu", focus.lazy);' passive/src/buster/compiler/focus.h
diff -u focus/src/buster/compiler/c_wavefront_pp.c passive/src/buster/compiler/c_wavefront_pp.c || true
(cd passive && run_locked "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Wl,--wrap=time -Isrc tools/wavefront/wf_cc.c ../fixed.c -o ../passive-cc)
sha256sum passive-cc
for name in sqlite3 shell lua33 musl1336 raddbg radbin lnk; do
    source "$root/workloads.sh"
    rep=1
    out=$root/out-$name-passive
    mkdir "$out"
    cd "$out"
    extra=()
    case "$name" in
        radbin|lnk|raddbg)
            cd "$fixtures/rad/raddebugger/build"
            extra=(-o "$out/$name.o")
            rep=1
            ;;
    esac
    for ((r=1; r<=rep; r++)); do
        run_locked "$root/passive-cc" -c -w "${args[@]}" "${extra[@]}" 2>"$root/passive-$name-$r.txt"
        if [[ $name == lnk ]]; then cmp "$root/stock-fixed.o" "$out/lnk.o"
        else diff -qr "$root/out-$name-stock" "$out"; fi
        echo "$name $r equal"
    done
    cd "$root"
done
