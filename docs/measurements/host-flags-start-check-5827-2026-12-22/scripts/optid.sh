#!/usr/bin/env bash
# optid.sh: buster-wf-opt --wf-opt -O2, a process per unit: exit status, message and object of both builds must agree. Writes out/opt_ok_*.list, the units that compile.
. "$HOME/buster-fast-bench/5827-claude/scripts/corp.sh"; O="$T/optid"; rm -rf "$O"; mkdir -p "$O"/{base,head}; export ROOT O
f1() { f=$1; shift; k=$(echo "$f" | md5sum | cut -c1-16); for v in base head; do "$ROOT/bin-$v/buster-wf-opt" --wf-opt -O2 "$@" -c "$f" -o "$O/$v/$k.o" > "$O/$v/$k.log" 2>&1; echo $? >> "$O/$v/$k.log"; sed -i "s,$O/$v,OUT,g" "$O/$v/$k.log"; done
  s=$(tail -1 "$O/head/$k.log"); if cmp -s "$O/base/$k.log" "$O/head/$k.log" && { [ "$s" != 0 ] || cmp -s "$O/base/$k.o" "$O/head/$k.o"; }; then echo "same $s $f"; else echo "DIFFERS $s $f"; fi; }
export -f f1
for c in sqlite shell raddbg radbin lnk lua musl; do args_for $c "$O/x.o"; A=(); F=(); skip=0
  for a in "${ARGS[@]}"; do if [ $skip = 1 ]; then skip=0; continue; fi; case "$a" in -o) skip=1;; -c) ;; *.c) F+=("$a");; *) A+=("$a");; esac; done
  printf '%s\0' "${F[@]}" | xargs -0 -P 14 -I{} bash -c 'f="$1"; shift; f1 "$f" "$@"' _ {} "${A[@]}" | sort > "$O/$c.txt"
  echo "buster-wf-opt $c: $(cut -d' ' -f1,2 "$O/$c.txt" | uniq -c | tr '\n' ' ')"; sed -n 's/^same 0 //p' "$O/$c.txt" > "$ROOT/out/opt_ok_$c.list"; done
rm -rf "$O"
