# issue: 6595
# on: cc O2
# what: one-byte thread-local globals are padded to 16 bytes and overflow .tdata at 16385 bytes
. "$LIB"
LIMIT=30
awk 'BEGIN {
    for (i = 0; i < 16385; i += 1) printf "_Thread_local unsigned char x%d = 1;\n", i;
    print "int check(void) { return x0 != 1 || x16384 != 1; }";
}' > a.c
if ! limited $T -std=c17 -c a.c -o a.o > ours.log 2>&1; then
    wrong "compile failed: $(head -1 ours.log | cut -c1-120)"
fi
tdata=$(size -A a.o 2>/dev/null | awk '$1 == ".tdata" { print $2; exit }')
[ -n "$tdata" ] || wrong "no .tdata section"
[ "$tdata" -eq 16385 ] || wrong ".tdata is $tdata bytes instead of 16385"
right ".tdata is $tdata bytes"
