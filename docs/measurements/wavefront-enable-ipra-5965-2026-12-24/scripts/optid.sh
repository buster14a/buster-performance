#!/usr/bin/env bash
# optid.sh: buster-wf-opt --wf-opt -O2, per unit across all 7 corpora: exit status, message and object must match between noipra and ipra.
# Writes out/opt_ok_*.list for units that compile with exit 0.
set -euo pipefail
. "$HOME/buster-fast-bench/5965-agy/scripts/corp.sh"
O="$T/optid"; rm -rf "$O"; mkdir -p "$O"/{noipra,ipra}
export ROOT O
f1() {
  local f="$1"; shift
  local k; k=$(printf '%s' "$f" | md5sum | cut -c1-16)
  for v in noipra ipra; do
    set +e
    "$ROOT/bin-$v/buster-wf-opt" --wf-opt -O2 "$@" -c "$f" -o "$O/$v/$k.o" > "$O/$v/$k.log" 2>&1
    local rc=$?
    set -e
    echo "$rc" >> "$O/$v/$k.log"
    sed -i "s,$O/$v,OUT,g" "$O/$v/$k.log"
  done
  local s; s=$(tail -1 "$O/ipra/$k.log")
  if cmp -s "$O/noipra/$k.log" "$O/ipra/$k.log" && { [ "$s" != 0 ] || cmp -s "$O/noipra/$k.o" "$O/ipra/$k.o"; }; then
    echo "same $s $f"
  else
    echo "DIFFERS $s $f"
  fi
}
export -f f1
fail=0
for c in sqlite shell raddbg radbin lnk lua musl; do
  args_for "$c" "$O/x.o"
  A=(); F=(); skip=0
  for a in "${ARGS[@]}"; do
    if [ "$skip" = 1 ]; then skip=0; continue; fi
    case "$a" in
      -o) skip=1 ;;
      -c|-O0) ;;
      *.c) F+=("$a") ;;
      *) A+=("$a") ;;
    esac
  done
  printf '%s\0' "${F[@]}" | xargs -0 -P 14 -I{} bash -c 'f="$1"; shift; f1 "$f" "$@"' _ {} "${A[@]}" | LC_ALL=C sort > "$O/$c.txt"
  echo "buster-wf-opt $c: $(cut -d' ' -f1,2 "$O/$c.txt" | uniq -c | tr '\n' ' ')"
  if grep -q '^DIFFERS ' "$O/$c.txt"; then
    grep '^DIFFERS ' "$O/$c.txt" | head -n 5
    fail=1
  fi
  sed -n 's/^same 0 //p' "$O/$c.txt" > "$ROOT/out/opt_ok_$c.list"
done
rm -rf "$O"
exit "$fail"
