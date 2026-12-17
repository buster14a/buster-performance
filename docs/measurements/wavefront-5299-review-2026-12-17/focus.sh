#!/usr/bin/env bash
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
export TZ=UTC
cp -R stock focus
(cd focus && git apply -p2 ../focus.patch && run_locked "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Wl,--wrap=time -Isrc tools/wavefront/wf_cc.c ../fixed.c -o ../focus-cc)
sha256sum focus-cc
for name in sqlite3 shell lua33 musl1336 raddbg radbin lnk; do
    source "$root/workloads.sh"
    rep=1
    out=$root/out-$name-focus
    mkdir "$out"
    cd "$out"
    extra=()
    case "$name" in
        radbin|lnk|raddbg)
            cd "$fixtures/rad/raddebugger/build"
            extra=(-o "$out/$name.o")
            rep=5
            ;;
    esac
    for ((r=1; r<=rep; r++)); do
        run_locked "$root/focus-cc" -c -w "${args[@]}" "${extra[@]}" 2>"$root/focus-$name-$r.txt"
        if [[ $name == lnk ]]; then cmp "$root/stock-fixed.o" "$out/lnk.o"
        else diff -qr "$root/out-$name-stock" "$out"; fi
        echo "$name $r equal"
    done
    cd "$root"
done
