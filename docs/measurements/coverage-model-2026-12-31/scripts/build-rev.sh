#!/usr/bin/env bash
# build-rev.sh REV [cc|opt|ld ...]: builds buster-cc, buster-opt and buster-ld of a revision into $COV/bin/REV/{cc,opt,ld}.
# -O1 (LEVEL sets another; -O0 builds in seconds) and none of the drivers' tuning flags: the pilots ask what the programs write, not how fast. COV defaults to /dev/shm/cov
# and BUSTER to the checkout of buster14a/buster. What is there already isn't built again.
set -euo pipefail
cov=${COV:-/dev/shm/cov}
buster=${BUSTER:-/home/user/buster}
rev=$(git -C "$buster" rev-parse --short=8 "$1^{commit}")
shift
what=("$@")
[ ${#what[@]} -gt 0 ] || what=(cc opt ld)
src=$cov/src-$rev
bin=$cov/bin/$rev
mkdir -p "$bin"
(
    flock 9
    [ -d "$src" ] || git -C "$buster" worktree add -q --detach "$src" "$rev"
) 9> "$cov/.worktrees"
cd "$src"
host=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
flags=("${LEVEL:--O1}" "${host[@]}" -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -w -Isrc)
start=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
first() { for f in "$@"; do if [ -e "$f" ]; then echo "$f"; return; fi; done; }
for w in "${what[@]}"; do
    exec 8> "$bin/.$w.lock"
    flock 8
    [ ! -x "$bin/$w" ] || continue
    case $w in
    cc) clang "${flags[@]}" "$(first src/buster/app/cc.c tools/wavefront/wf_cc.c)" -o "$bin/cc.tmp" "${start[@]}" ;;
    opt) clang "${flags[@]}" "$(first src/buster/app/opt.c tools/wavefront/wf_opt_cc.c)" -o "$bin/opt.tmp" "${start[@]}" ;;
    ld)
        BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector ./build.sh --config Release --target buster-ld > "$bin/ld.log" 2>&1
        cp "$(find build -name buster-ld -type f -perm -u+x | head -1)" "$bin/ld.tmp"
        ;;
    esac
    mv "$bin/$w.tmp" "$bin/$w"
done
printf '%s %s\n' "$rev" "$(cd "$bin" && sha256sum cc opt ld 2> /dev/null | awk '{ printf "%s=%.12s ", $2, $1 }')"
