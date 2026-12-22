#!/usr/bin/env bash
# benchpress side: optpair.sh "PADS" REPS: cold buster-wf-opt --wf-opt -O2, position-independent against fixed-address, four copies: sqlite3.c, and batches of the Lua and musl units it accepts.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh; R="$2"
ok() { l="$D/out/opt_ok_$1.list"; [ -s "$l" ] || { a=("${@:3}"); eval "F=(\"\${$2[@]}\")"; export D T; printf '%s\n' "${F[@]}" | xargs -P 14 -I{} bash -c 'f="$1"; shift; o=$(mktemp "$T/okXXXXXX"); "$D/bin-omain/buster-wf-opt" --wf-opt -O2 "$@" -c "$f" -o "$o" >/dev/null 2>&1 && echo "$f"; rm -f "$o"' _ {} "${a[@]}" | sort > "$l"; }; }
args_for musl; MF=(); for a in "${ARGS[@]}"; do case "$a" in *.c|-c) ;; *) MF+=("$a");; esac; done; LF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
ok lua LUA_FILES "${LF[@]}"; ok musl MUSL_FILES "${MF[@]}"; mapfile -t LO < "$D/out/opt_ok_lua.list"; mapfile -t MO < "$D/out/opt_ok_musl.list"; echo "accepted: lua ${#LO[@]}, musl ${#MO[@]}"
mkdir -p "$T/ob"; cd "$T/ob"
for p in $1; do q="$p"; [ "$p" = 0 ] && q=""; for c in sqlite lua musl; do
  case $c in sqlite) args_for sqlite "$T/ob/s.o"; A=("${ARGS[@]:1}");; lua) A=("${LF[@]}" -c "${LO[@]}");; musl) A=("${MF[@]}" -c "${MO[@]}");; esac
  "$D/proto/wf_bench" --reps "$R" --copies 4 --copy-dir "$T" --raw "$D/out/pair_opt${q}_${c}_o$q.raw" --pair -- main "$D/bin-omain$q/buster-wf-opt" --wf-opt -O2 "${A[@]}" ::: nopie "$D/bin-onopie$q/buster-wf-opt" --wf-opt -O2 "${A[@]}" 2>&1 | grep -iE "error|fail"; done; done; rm -rf "$T/ob"
