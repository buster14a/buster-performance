#!/usr/bin/env bash
set -euo pipefail
REPO=/home/antigravity/buster14a/buster
WORK=/tmp/b2-5620
TC=$(BUSTER_SOURCE_ROOT="$REPO" "$HOME/.cache/buster/ci-tools-2/session-toolchain" layout | tail -n 1)
export PATH="$TC:$PATH"

mapfile -d '' -t Z5 < <(cd "$REPO" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
V3=(-march=x86-64-v3 -maes)
OPT_COMPILE=(-O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -fno-pie -Isrc)
OPT_LINK=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)

# Prepare WKOX worktree = WKO + X
git -C "$REPO" worktree prune
dst="$WORK/arms/WKOX"
rm -rf "$dst"
git -C "$REPO" worktree add --detach "$dst" HEAD >/dev/null 2>&1
(
    cd "$dst"
    git apply "$WORK/patches/k5.diff"
    python3 "$WORK/make_w9o.py" src/buster/compiler/opt/b2_soa.c
    python3 "$WORK/make_x.py" "$dst"
)

mkdir -p "$WORK/opt-v3" "$WORK/opt-z5"

build_opt() {
    local arm=$1
    local src="$WORK/arms/$arm"
    cd "$src"
    mkdir -p "$WORK/opt-v3/$arm" "$WORK/opt-z5/$arm"
    # Build v3 buster-opt for local verification
    clang "${V3[@]}" "${OPT_COMPILE[@]}" src/buster/app/opt.c -o "$WORK/opt-v3/$arm/buster-opt" "${OPT_LINK[@]}"
    # Build znver5 buster-opt at pads 0 and 528 (matches wf_bench --sweep pads)
    for pad in 0 528; do
        clang "${Z5[@]}" "${OPT_COMPILE[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$pad -c src/buster/app/opt.c -o "$WORK/opt-z5/$arm/opt-$pad.o"
        clang -DWF_PAD_BYTES=$pad -c src/buster/tools/dev/pad.c -o "$WORK/opt-z5/$arm/pad-$pad.o"
        clang "$WORK/opt-z5/$arm/pad-$pad.o" "$WORK/opt-z5/$arm/opt-$pad.o" -o "$WORK/opt-z5/$arm/buster-opt-$pad" "${OPT_LINK[@]}"
        rm -f "$WORK/opt-z5/$arm/opt-$pad.o" "$WORK/opt-z5/$arm/pad-$pad.o"
    done
    echo "BUILT OPT $arm"
}

for arm in BASE WKO X WKOX; do
    build_opt "$arm" &
done
wait
echo "ALL OPT ARMS BUILT"
