# issue: 6378
# on: cc O2
# what: block-scope extern declarations under #pragma GCC visibility push(hidden) get default visibility
. "$LIB"
cat > a.c <<'E'
#pragma GCC visibility push(hidden)
int f(void)
{
    extern int blockext;
    extern int blockfn(int);
    return blockext + blockfn(2);
}
#pragma GCC visibility pop
E
limited $T -c a.c -o ours.o > ours.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s ours.o ] || wrong "refused or failed, status $st: $(head -1 ours.log)"
bad=$(readelf -sW ours.o | awk '$5=="GLOBAL" && ($8=="blockext" || $8=="blockfn") { seen++; if ($6 != "HIDDEN") bad = bad $8 ":" $6 " " } END { if (seen < 2) print "missing"; else if (bad != "") print bad }')
[ -z "$bad" ] || wrong "$bad"
right "block-scope externs are hidden"
