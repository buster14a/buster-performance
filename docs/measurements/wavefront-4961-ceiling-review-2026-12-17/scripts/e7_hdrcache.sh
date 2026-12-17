#!/usr/bin/env bash
# E7: what the existing opt-in on-disk header cache (--hdr-cache DIR) gives a fresh process today.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="$DIR/base/buster-wf-cc-p0"
OUT=/dev/shm/wf_e7_claude
rm -rf "$OUT"; mkdir -p "$OUT/hc"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
LUA=~/buster-fast-bench/wf-ceiling-agy/corpora/lua/lua-5.4.8/src
printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > "$OUT/hello.c"
printf '#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdint.h>\n#include <math.h>\nint main(void){return 0;}\n' > "$OUT/five.c"
run() { # label, args...
  local label="$1"; shift
  "$CC" "$@" >/dev/null 2>&1 || { echo "$label: FAILED"; return 0; }
  "$CC" "$@" >/dev/null 2>&1 || true
  local line
  line=$(taskset -c 2 perf stat -r 25 -x, -e cycles:u -e cycles:k -- "$CC" "$@" 2>&1 >/dev/null | awk -F, '{printf "%s=%.3fM ", $3, $1/1e6}')
  echo "$label: $line"
}
cd "$OUT"
for u in "$OUT/hello.c" "$OUT/five.c" "$LUA/lstrlib.c" "$LUA/lapi.c" "$LUA/lvm.c"; do
  b=$(basename "$u")
  run "plain   $b" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$u" -o "$OUT/a.o"
  run "hdrcache $b" --hdr-cache "$OUT/hc" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$u" -o "$OUT/b.o"
  cmp "$OUT/a.o" "$OUT/b.o" >/dev/null 2>&1 && echo "   objects identical" || echo "   objects DIFFER"
done
args_for sqlite; run "plain   sqlite3.c" "${ARGS[@]}"; cp "$OUT/o.o" "$OUT/ref.o"; run "hdrcache sqlite3.c" --hdr-cache "$OUT/hc" "${ARGS[@]}"; cmp "$OUT/o.o" "$OUT/ref.o" >/dev/null 2>&1 && echo "   objects identical" || echo "   objects DIFFER"
args_for radbin; run "plain   radbin" "${ARGS[@]}"; cp "$OUT/o.o" "$OUT/ref.o"; run "hdrcache radbin" --hdr-cache "$OUT/hc" "${ARGS[@]}"; cmp "$OUT/o.o" "$OUT/ref.o" >/dev/null 2>&1 && echo "   objects identical" || echo "   objects DIFFER"
du -sh "$OUT/hc"; ls "$OUT/hc" | wc -l
