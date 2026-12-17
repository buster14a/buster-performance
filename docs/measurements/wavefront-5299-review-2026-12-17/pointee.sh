#!/usr/bin/env bash
# Run after spare.sh, with the original direct-pointee patch in this directory.
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
export EXCLUSIVE_TITLE="Wavefront direct pointee placement census"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5278
export TZ=UTC
echo 'da2ea51a61536c8323f9822b4d79ae478c457bfec14e4c95ebbbb69c437dd98d  original-pointee.patch' | sha256sum -c -
cp -R spare shifted
(cd shifted && git apply --verbose ../original-pointee.patch && run_locked "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Wl,--wrap=time -Isrc tools/wavefront/wf_cc.c ../fixed.c -o ../shifted-cc)
sha256sum shifted-cc
for name in sqlite3 shell lua33 musl1336 raddbg radbin lnk; do
    echo "=== $name ==="
    source "$root/workloads.sh"
    out=$root/out-$name-shifted
    mkdir "$out"
    cd "$out"
    extra=()
    case "$name" in
        radbin|lnk|raddbg)
            cd "$fixtures/rad/raddebugger/build"
            extra=(-o "$out/$name.o")
            ;;
    esac
    run_locked "$root/shifted-cc" -c -w "${args[@]}" "${extra[@]}" 2>"$root/shifted-$name.txt"
    cd "$root"
    grep -E '^(locked |review |loccensus )' "shifted-$name.txt"
    grep -q '^review .* failures=0 ' "shifted-$name.txt"
    objects=0
    changed=0
    for target in "$out"/*.o; do
        original=out-$name-spare/${target##*/}
        test -f "$original"
        objects=$((objects+1))
        if ! cmp -s "$original" "$target"; then changed=$((changed+1)); fi
    done
    test "$objects" = "$(find "out-$name-spare" -name '*.o' | wc -l)"
    echo "$name objects=$objects changed=$changed"
done
