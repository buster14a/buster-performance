#!/bin/bash
# run.sh WFCC [opts]: paren vs plain objects over cases.txt
C=$1; shift; D=$(mktemp -d -p .); i=0; bad=0
while IFS= read -r l; do i=$((i+1)); printf '%s\n' "$l" > $D/x.c
 clang -std=gnu17 -w -c '-DP(x)=(x)' $D/x.c -o $D/c.o 2>/dev/null || echo "CLANG-REFUSES: $l"
 $C "$@" -std=gnu17 -c '-DP(x)=(x)' $D/x.c -o $D/p.o 2>$D/e; r=$?
 $C "$@" -std=gnu17 -c '-DP(x)=x' $D/x.c -o $D/q.o 2>$D/e2; r2=$?
 if [ $r2 != 0 ]; then echo "PLAIN-FAILS $i: $(head -1 $D/e2) :: $l"; bad=$((bad+1)); elif [ $r != 0 ]; then echo "REFUSED $i: $(head -1 $D/e) :: $l"; bad=$((bad+1)); elif ! cmp -s $D/p.o $D/q.o; then echo "DIFF $i: $l"; bad=$((bad+1)); fi
done < cases.txt; echo "bad $bad of $i"; rm -r $D
