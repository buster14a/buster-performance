#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5213-5229/scripts/common.sh
BIN="$ROOT/bin/buster-wf-cc-stock-fixed"
OUT="$ROOT/out/stock_objs"
rm -rf "$OUT"
mkdir -p "$OUT"/{sqlite3,shell,sqlite3_nolib,shell_nolib,radbin,lnk,raddbg,lua33,musl1336}

for name in sqlite3 shell sqlite3_nolib shell_nolib radbin lnk raddbg; do
    source "$ROOT/scripts/workloads.sh"
    echo "=== REF OBJ: $name ==="
    if [ -n "$wdir" ]; then
        run_locked bash -c "cd \"$wdir\" && exec \"$BIN\" -c -w \"\$@\" -o \"$OUT/$name/$name.o\"" -- "${args[@]}"
    else
        run_locked "$BIN" -c -w "${args[@]}" -o "$OUT/$name/$name.o"
    fi
    (cd "$OUT/$name" && sha256sum "$name.o") > "$ROOT/baseline/ref_${name}.sha256"
    cat "$ROOT/baseline/ref_${name}.sha256"
done

for name in lua33 musl1336; do
    source "$ROOT/scripts/workloads.sh"
    echo "=== REF OBJ: $name ==="
    run_locked bash -c "cd \"$OUT/$name\" && exec \"$BIN\" -c -w \"\$@\"" -- "${args[@]}"
    (cd "$OUT/$name" && LC_ALL=C sha256sum *.o | sort) > "$ROOT/baseline/ref_${name}.sha256"
    wc -l "$ROOT/baseline/ref_${name}.sha256"
done
