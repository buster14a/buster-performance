# issue: 6305
# on: ld
# what: a clang call-graph-profile object with an SHT_REL relocation section is refused as malformed
. "$LIB"
printf '.text\n.globl f\nf: ret\n.cg_profile f,f,3\n' > w.s
$CLANG -c w.s -o w.o || unsure "clang can't assemble w.s"
limited $LD -r w.o -o x.o > ld.log 2>&1
st=$?
if [ $st -eq 0 ] && [ -s x.o ]; then
    right "relocatable link accepts the call-graph-profile object"
fi
if [ $st -eq 124 ] || [ $st -ge 128 ]; then
    wrong "link crashed or timed out, status $st"
fi
wrong "link failed with status $st: $(head -1 ld.log)"
