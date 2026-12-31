#!/usr/bin/env bash
# build-fast.sh REV cc|opt: a driver of REV at -O0 for bisecting, into $COV/bin/REV/{cc,opt}, from an export of the sources that is deleted afterwards.
set -euo pipefail
cov=${COV:-/dev/shm/cov}
buster=${BUSTER:-/home/user/buster}
rev=$1
w=$2
bin=$cov/bin/$rev
mkdir -p "$bin"
exec 8> "$bin/.$w.lock"
flock 8
[ ! -x "$bin/$w" ] || exit 0
src=$(mktemp -d "$cov/export-XXXXXX")
trap 'rm -rf "$src"' EXIT
git -C "$buster" archive "$rev" src | tar -x -C "$src"
git -C "$buster" archive "$rev" tools/wavefront 2> /dev/null | tar -x -C "$src" 2> /dev/null || true
cd "$src"
case $w in
cc) f=src/buster/app/cc.c; [ -e $f ] || f=tools/wavefront/wf_cc.c ;;
opt) f=src/buster/app/opt.c; [ -e $f ] || f=tools/wavefront/wf_opt_cc.c ;;
esac
clang -O0 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -w -Isrc "$f" -o "$bin/$w.tmp" \
    -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
mv "$bin/$w.tmp" "$bin/$w"
