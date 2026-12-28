#!/bin/bash
# chk.sh FILE: each line a unit after common declarations; clang | gcc | drivers
S=/tmp/claude-0/s/121489920569/scratchpad; P='typedef int A[3]; typedef int F(int); struct P { int x; }; union U { int i; float f; }; typedef int V __attribute__((vector_size(16))); struct I; enum E { E0 }; typedef __builtin_va_list va;'
one() { n=$1; l=$2; f=$S/c/$n.c; printf '%s\n%s\n' "$P" "$l" > $f; r=
 for c in "clang -std=gnu17 -w -c" "gcc -std=gnu17 -w -c" "$S/bin/w/buster-cc -w -c" "$S/bin/w/buster-opt --wf-opt -O2 -w -c"; do if m=$($c $f -o $S/c/$n.o 2>&1); then r="$r ok "; else r="$r NO "; fi; w=$(echo "$m" | grep -m1 -o 'error: .*' | cut -c8-70); [[ $c == clang* ]] && cm=$w; [[ $c == *buster-cc* ]] && bm=$w; done
 set -- $r; k=; [ $1 != $3 ] && [ $2 != $3 ] && k="<<<"; [ $1 != $3 ] && k="<$k"; [ $3 != $4 ] && k="$k opt"; echo "$r $k | $l | $cm | $bm"; }
export -f one; export S P; nl -ba -s'	' "$1" | sed 's/^ *//' | while IFS=$'\t' read -r n l; do printf '%s\0%s\0' "$n" "$l"; done | xargs -0 -P4 -n2 bash -c 'one "$1" "$2"' _ | sort -t'|' -k2
