#!/bin/bash
# usage: run.sh CC
CC=$1; out=$(mktemp -d)
printf '#include <stdio.h>\nextern unsigned long v, w, fv(void), fw(void);\nint main(void){printf("%%lu %%lu %%lu %%lu\\n", v, w, fv(), fw());return 0;}\n' > $out/h.c
clang -c $out/h.c -o $out/h.o
while IFS='|' read -r name decl ve we; do
  printf '%s\nunsigned long v = %s; unsigned long w = %s;\nunsigned long fv(void) { return %s; }\nunsigned long fw(void) { return %s; }\n' "$decl" "$ve" "$we" "$ve" "$we" > $out/$name.c
  clang -std=c17 -w -c $out/$name.c -o $out/$name.clang.o 2>/dev/null; cs=$?
  if [ $cs = 0 ]; then clang -no-pie $out/h.o $out/$name.clang.o -o $out/c 2>/dev/null && cr=$($out/c) || cr="(link fail)"; else cr="(clang err)"; fi
  msg=$($CC -std=c17 -c $out/$name.c -o $out/$name.o 2>&1); bs=$?
  if [ $bs = 0 ]; then clang -no-pie $out/h.o $out/$name.o -o $out/b 2>/dev/null && br=$($out/b) || br="(link fail)"; [ "$br" = "$cr" ] && st=MATCH || st=WRONG; else br="exit $bs: $(echo $msg | head -c 100)"; st=REFUSED; [ -e $out/$name.o ] && st="REFUSED-BUT-OBJ"; fi
  printf '%-7s %-8s clang=%-44s wf=%s\n' "$name" "$st" "$cr" "$br"
done < cases.txt
while IFS='|' read -r name src; do
  echo "$src" > $out/$name.c
  clang -std=c17 -w -c $out/$name.c -o $out/$name.clang.o
  cr=$(readelf -sW $out/$name.clang.o | awk '$4=="OBJECT"||$4=="TLS"{sub(/^f\./,"",$8);print $8"@"$2"+"$3}' | sort | tr '\n' ' '; readelf -SW $out/$name.clang.o | sed 's/\[ */[/' | awk '$2~/^\.t?bss$/ && $6!~/^0+$/{print $2"="$6}' | tr '\n' ' ')
  rm -f $out/$name.o; msg=$($CC -std=c17 -c $out/$name.c -o $out/$name.o 2>&1); bs=$?
  if [ $bs = 0 ]; then br=$(readelf -sW $out/$name.o | awk '$4=="OBJECT"||$4=="TLS"{sub(/^f\./,"",$8);print $8"@"$2"+"$3}' | sort | tr '\n' ' '; readelf -SW $out/$name.o | sed 's/\[ */[/' | awk '$2~/^\.t?bss$/ && $6!~/^0+$/{print $2"="$6}' | tr '\n' ' '); [ "$br" = "$cr" ] && st=MATCH || st=WRONG; else br="exit $bs: $(echo $msg | head -c 100)"; st=REFUSED; [ -e $out/$name.o ] && st="REFUSED-BUT-OBJ"; fi
  printf '%-7s %-8s\n   clang=%s\n   wf   =%s\n' "$name" "$st" "$cr" "$br"
done < glob.txt
while IFS='|' read -r name src; do
  echo "$src" > $out/$name.c
  clang -std=c17 -w -O0 -c $out/$name.c -o $out/$name.clang.o
  rm -f $out/$name.o; msg=$($CC -std=c17 -c $out/$name.c -o $out/$name.o 2>&1); bs=$?
  if [ $bs = 0 ]; then br=$(objdump -d --no-show-raw-insn $out/$name.o | grep -E "sub +\\$.*rsp|rbp\)" | head -4 | awk '{$1="";print}' | tr '\n' ';'); st=ACCEPTED; else br="exit $bs: $(echo $msg | head -c 100)"; st=REFUSED; [ -e $out/$name.o ] && st="REFUSED-BUT-OBJ"; fi
  printf '%-7s %-8s %s\n' "$name" "$st" "$br"
done < loc.txt
rm -rf $out
