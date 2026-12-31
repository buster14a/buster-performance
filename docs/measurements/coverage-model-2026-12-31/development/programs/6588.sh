# issue: 6588
# on: cc O2
# what: a zero-initialized global array above 16 MiB is refused instead of placed in .bss
. "$LIB"
LIMIT=30
cat > a.c <<'E'
int a[4194305]={0};
int main(void){return a[0];}
E
limited $T -std=c17 -c a.c -o a.o > ours.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s a.o ] || wrong "status $st, $(head -1 ours.log)"
bytes=$(wc -c < a.o)
[ "$bytes" -lt 1000000 ] || wrong "object is $bytes bytes: zero array written as initialized data"
right "compiled, object is $bytes bytes"
