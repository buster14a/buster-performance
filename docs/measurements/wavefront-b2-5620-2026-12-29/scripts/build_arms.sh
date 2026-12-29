#!/usr/bin/env bash
set -euo pipefail
REPO=/home/antigravity/buster14a/buster
R=/home/antigravity/buster14a/buster-performance/docs/measurements/wavefront-b2-schedules-5620-2026-12-27
WORK=/tmp/b2-5620
TC=$(BUSTER_SOURCE_ROOT="$REPO" "$HOME/.cache/buster/ci-tools-2/session-toolchain" layout | tail -n 1)
export PATH="$TC:$PATH"

mapfile -d '' -t Z5 < <(cd "$REPO" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
V3=(-march=x86-64-v3 -maes)
COMMON=(-std=c17 -O3 -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc)

mkdir -p "$WORK/arms" "$WORK/v3" "$WORK/z5"

prepare_arm() {
    local arm=$1
    local dst="$WORK/arms/$arm"
    rm -rf "$dst"
    git -C "$REPO" worktree add --detach "$dst" HEAD >/dev/null 2>&1
    cd "$dst"
    case "$arm" in
        BASE) ;;
        K5)  git apply "$WORK/patches/k5.diff" ;;
        W9)  git apply "$WORK/patches/w9.diff" ;;
        L)   git apply "$WORK/patches/L.diff" ;;
        WK)  git apply "$WORK/patches/w9.diff" "$WORK/patches/k5.diff" ;;
        KL)  git apply "$WORK/patches/k5.diff" "$WORK/patches/L.diff" ;;
        WKL) git apply "$WORK/patches/w9.diff" "$WORK/patches/k5.diff" "$WORK/patches/L.diff" ;;
        W9P) git apply "$WORK/patches/w9.diff" "$WORK/patches/compact.diff" ;;
        W9U) git apply "$WORK/patches/w9.diff" "$WORK/patches/reuse.diff" ;;
    esac
    # Keep single_return clean on any arm containing W9
    if grep -q 'wf_b2_soa_push_homes' src/buster/compiler/opt/b2_soa.c; then
        python3 - <<'PY'
from pathlib import Path
p = Path("src/buster/compiler/opt/b2_soa.c")
s = p.read_text()
old = """    const bool phis = wf_b2_soa_phis_take_homes(sf, fn, ctx);
    if (hwords > 1u && !phis && wf_b2_soa_push_homes(arena, sf, fn, out, ctx, xacc, wl))
    {
        return true;
    }
    const size_t rows = (size_t)nb * (size_t)hwords;"""
new = """    const bool phis = wf_b2_soa_phis_take_homes(sf, fn, ctx);
    if (hwords > 1u && !phis && wf_b2_soa_push_homes(arena, sf, fn, out, ctx, xacc, wl))
    {
        ok = true;
    }
    else
    {
    const size_t rows = (size_t)nb * (size_t)hwords;"""
assert old in s, "missing w9 dispatch"
s = s.replace(old, new, 1)
old_end = """    arena->used = ctx->home_in != NULL ? (size_t)((const uint8_t*)(ctx->home_in + rows) - arena->base) : saved;
    return ok;"""
new_end = """    arena->used = ctx->home_in != NULL ? (size_t)((const uint8_t*)(ctx->home_in + rows) - arena->base) : saved;
    }
    return ok;"""
assert old_end in s, "missing fixpoint end"
s = s.replace(old_end, new_end, 1)
p.write_text(s)
PY
    fi
}

build_arm() {
    local arm=$1
    local dst="$WORK/arms/$arm"
    cd "$dst"
    mkdir -p "$WORK/v3/$arm" "$WORK/z5/$arm"
    # Build v3 verification binaries (self-test, verify, state)
    clang "${COMMON[@]}" "${V3[@]}" src/tests/compiler/opt/b2.c -lm -o "$WORK/v3/$arm/b2"
    clang "${COMMON[@]}" "${V3[@]}" "$R/kit/state.c" -lm -o "$WORK/v3/$arm/state"
    # Build znver5 timed binaries at pads 0, 512, 1024
    clang "${COMMON[@]}" "${Z5[@]}" -c src/tests/compiler/opt/b2.c -o "$WORK/z5/$arm/runner.o"
    for pad in 0 512 1024; do
        clang -std=c17 -O3 -DWF_PAD_BYTES=$pad -c src/buster/tools/dev/pad.c -o "$WORK/z5/$arm/pad-$pad.o"
        clang -fuse-ld=lld -no-pie "$WORK/z5/$arm/pad-$pad.o" "$WORK/z5/$arm/runner.o" -lm -o "$WORK/z5/$arm/$arm-$pad"
        nm -S --size-sort "$WORK/z5/$arm/$arm-$pad" > "$WORK/z5/$arm/$arm-$pad.symbols"
    done
    echo "BUILT $arm"
}

ARMS=(BASE K5 W9 L WK KL WKL W9P W9U)
for arm in "${ARMS[@]}"; do
    prepare_arm "$arm"
done
# Build in parallel (4 jobs)
pids=()
for arm in "${ARMS[@]}"; do
    build_arm "$arm" &
    pids+=($!)
    if [ "${#pids[@]}" -ge 4 ]; then
        wait "${pids[0]}"
        pids=("${pids[@]:1}")
    fi
done
for pid in "${pids[@]}"; do
    wait "$pid"
done
# Build znver5 pairs driver too
clang -std=c17 -O3 -Wall -Wextra -Werror "$R/kit/pairs.c" -lm -o "$WORK/z5/pairs"
echo "ALL ARMS BUILT"
