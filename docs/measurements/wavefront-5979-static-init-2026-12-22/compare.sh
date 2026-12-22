S=/tmp/claude-0/s/675215106676/scratchpad; P=$(mktemp -d); cd $P
while IFS= read -r l; do echo "$l" > q.c
for c in clang gcc; do $c -std=gnu17 -w -c q.c -o $c.o 2>/dev/null && printf -v $c '%s' "$(printf 'extern int printf(const char*,...);extern unsigned char a[];extern unsigned long z;int main(void){for(unsigned long i=0;i<%s;i++)printf("%%02x",a[i]);return 0;}' "$(nm -S $c.o | awk '$4=="a"{print "0x"$2}')" > m.c; $c -w -no-pie m.c $c.o -o x 2>/dev/null && ./x)" || printf -v $c refuse; done
for b in "$@"; do if ../$b -std=gnu17 -w -c q.c -o w.o 2>e 2>/dev/null; then :; fi; if $S/bin/$b -std=gnu17 -w -c q.c -o w.o 2>e; then r=$(printf 'extern int printf(const char*,...);extern unsigned char a[];int main(void){for(unsigned long i=0;i<%s;i++)printf("%%02x",a[i]);return 0;}' "$(nm -S w.o | awk '$4=="a"{print "0x"$2}')" > m.c; clang -w -no-pie m.c w.o -o x 2>/dev/null && ./x); else r="refuse"; fi
s=ok; [ "$r" = refuse ] && { [ "$clang" = refuse ] && s=ok || s=REFUSED; }; [ "$r" != refuse ] && [ "$r" != "$clang" ] && { [ "$clang" = refuse ] && s=ACCEPTS || s=WRONG; }
printf '%s:%-8s ' $b $s; done; echo " $l   [clang $clang gcc $gcc last $r]"; done
