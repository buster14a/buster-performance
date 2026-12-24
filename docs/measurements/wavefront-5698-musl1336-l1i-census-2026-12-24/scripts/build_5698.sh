#!/usr/bin/env bash
set -euo pipefail

W="$HOME/buster-fast-bench/5698-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
SRC="$W/src"
BIN="$W/bin"
mkdir -p "$BIN" "$W/raw"

echo "=== Host / Toolchain ==="
uname -a
"$CLANG" --version | head -n 2

echo "=== Host Zen 5 Flags ==="
mapfile -d '' -t zen5 < <(cd "$SRC" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
printf 'zen5 flags: %s\n' "${zen5[*]}"

read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' "$SRC/tools/wavefront/drivers.flags")
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' "$SRC/tools/wavefront/drivers.flags")
printf 'compile flags: %s\n' "${compile[*]}"
printf 'link flags: %s\n' "${link[*]}"

echo "=== Building stock buster-wf-cc ==="
"$CLANG" "${zen5[@]}" "${compile[@]}" -I"$SRC/src" -I"$SRC/tools/wavefront" "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/buster-wf-cc" "${link[@]}"

echo "=== Building buster-wf-cc-unit (BUSTER_WF_ENABLE_TRACE=0) ==="
"$CLANG" "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_ENABLE_TRACE=0 -I"$SRC/src" -I"$SRC/tools/wavefront" "$W/wf_census_5698.c" -o "$BIN/buster-wf-cc-unit" "${link[@]}"

echo "=== Building buster-wf-cc-stages (BUSTER_WF_ENABLE_TRACE=1) ==="
"$CLANG" "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_ENABLE_TRACE=1 -I"$SRC/src" -I"$SRC/tools/wavefront" "$W/wf_census_5698.c" -o "$BIN/buster-wf-cc-stages" "${link[@]}"

echo "=== ELF Section Comparison ==="
for b in buster-wf-cc buster-wf-cc-unit buster-wf-cc-stages; do
    echo "--- $b ---"
    readelf -S -W "$BIN/$b" | grep -E 'Name|\.text'
done

echo "=== Binary SHA-256 ==="
sha256sum "$BIN/buster-wf-cc" "$BIN/buster-wf-cc-unit" "$BIN/buster-wf-cc-stages" > "$W/raw/binaries.sha256"
cat "$W/raw/binaries.sha256"

echo "=== Generating exact musl1336 unit list (matching wf_bench_corpora.c) ==="
python3 - <<'PY' > "$W/musl1336.list"
import os
corpus = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
root = os.path.join(corpus, "libc/musl/src")
parts = sorted(
    os.path.join(root, d)
    for d in os.listdir(root)
    if not d.startswith(".") and os.path.isdir(os.path.join(root, d))
)
seen = set()
units = []
for p in (0, 1):
    for part in parts:
        d = os.path.join(part, "x86_64") if p == 0 else part
        if not os.path.isdir(d):
            continue
        files = sorted(
            os.path.join(d, f)
            for f in os.listdir(d)
            if f.endswith(".c") and os.path.isfile(os.path.join(d, f))
        )
        for fp in files:
            bn = os.path.basename(fp)
            if bn not in seen:
                seen.add(bn)
                units.append(fp)
assert len(units) == 1336, f"expected 1336, got {len(units)}"
for u in units:
    print(u)
PY
wc -l "$W/musl1336.list"
sha256sum "$W/musl1336.list"
echo "BUILD_5698_OK"
