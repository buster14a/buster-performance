#!/usr/bin/env bash
# Needs the upstream placement probe and the reference outputs described in README.md.
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
export EXCLUSIVE_TITLE="Wavefront local placement and save set overlap"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5300
export TZ=UTC
echo '772e28f84e3f82437c7b899ddc4592b356e0be7a1b28997cb83c293c1cb26796  original-placement.patch' | sha256sum -c -
sed '1c--- a/src/buster/compiler/c_wavefront_lower.c
2c+++ b/src/buster/compiler/c_wavefront_lower.c' original-placement.patch >base-placement.patch
cp -R stock spare
(cd spare && git apply ../base-placement.patch && git apply -p2 ../spare.patch && run_locked "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Wl,--wrap=time -Isrc tools/wavefront/wf_cc.c ../fixed.c -o ../spare-cc)
sha256sum spare-cc
for name in sqlite3 shell lua33 musl1336 raddbg radbin lnk; do
    echo "=== $name ==="
    source "$root/workloads.sh"
    out=$root/out-$name-spare
    mkdir "$out"
    cd "$out"
    extra=()
    case "$name" in
        radbin|lnk|raddbg)
            cd "$fixtures/rad/raddebugger/build"
            extra=(-o "$out/$name.o")
            ;;
    esac
    run_locked "$root/spare-cc" -c -w "${args[@]}" "${extra[@]}" 2>"$root/spare-$name.txt"
    cd "$root"
    grep -E '^(locked |review |loccensus )' "spare-$name.txt"
    grep -q '^review .* failures=0 ' "spare-$name.txt"
    if [[ $name == lnk ]]; then cmp stock-fixed.o "$out/lnk.o"
    else diff -qr "out-$name-stock" "$out"; fi
    echo "$name equal $(find "$out" -name '*.o' | wc -l)"
done
