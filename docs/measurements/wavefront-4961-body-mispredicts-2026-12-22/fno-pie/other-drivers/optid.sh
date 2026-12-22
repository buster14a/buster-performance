#!/usr/bin/env bash
# benchpress side: optid.sh: buster-wf-opt (--wf-opt -O2, file by file) and the stage driver buster-wf, position-independent against fixed-address build: exit status, message and object must agree.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh; O="$T/oi"; rm -rf "$O"; mkdir -p "$O"/{main,nopie}
export D T O
f1() { f=$1; shift; k=$(echo "$f" | md5sum | cut -c1-16); for v in main nopie; do "$D/bin-o$v/buster-wf-opt" --wf-opt -O2 "$@" -c "$f" -o "$O/$v/$k.o" > "$O/$v/$k.log" 2>&1; echo $? >> "$O/$v/$k.log"; done
  s=$(tail -1 "$O/nopie/$k.log"); if cmp -s "$O/main/$k.log" "$O/nopie/$k.log" && { [ "$s" != 0 ] || cmp -s "$O/main/$k.o" "$O/nopie/$k.o"; }; then echo "same $s"; else echo "DIFFERS $f"; fi; }
export -f f1
args_for musl; MF=(); for a in "${ARGS[@]}"; do case "$a" in *.c|-c) ;; *) MF+=("$a");; esac; done
echo "opt musl:"; printf '%s\n' "${MUSL_FILES[@]}" | xargs -P 14 -I{} bash -c 'f="$1"; shift; f1 "$f" "$@"' _ {} "${MF[@]}" | sort | uniq -c
echo "opt lua:"; printf '%s\n' "${LUA_FILES[@]}" | xargs -P 14 -I{} bash -c 'f="$1"; shift; f1 "$f" "$@"' _ {} -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX | sort | uniq -c
for c in sqlite shell raddbg radbin lnk; do args_for $c "$O/x.o"; n=${#ARGS[@]}; echo "opt $c: $(f1 "${ARGS[$((n-3))]}" $(printf '%q ' "${ARGS[@]:1:$((n-4))}" | sed 's/-c //') 2>/dev/null)"; done
for c in sqlite shell raddbg radbin lnk; do ( for v in main nopie; do args_for "$c" "$O/s_${c}_$v.o"; "$D/bin-$v/buster-wf" "${ARGS[@]}" >/dev/null 2>&1; done; [ -s "$O/s_${c}_main.o" ] && cmp "$O/s_${c}_main.o" "$O/s_${c}_nopie.o" && echo "stage driver $c identical, $(stat -c %s "$O/s_${c}_nopie.o") bytes" ) & done; wait
rm -rf "$O"
