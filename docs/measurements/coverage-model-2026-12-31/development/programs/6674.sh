# issue: 6674
# on: ld
# what: a partial link of 65,280 or more sections truncates or refuses the section count
. "$LIB"
LIMIT=30
cat > many.s <<'E'
.altmacro
.macro f n
.section .text.f\n,"axG",@progbits,f\n,comdat
.weak f\n
f\n: ret
.endm
.set i,0
.rept 40000
f %i
.set i,i+1
.endr
E
$CLANG -c many.s -o many.o > assemble.log 2>&1 || unsure "clang failed to assemble many.s"
limited "$LD" -r many.o -o merged.o > link.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s merged.o ] || wrong "partial link failed, status $st: $(head -1 link.log | cut -c1-120)"
count=$(readelf -hW merged.o 2>/dev/null | sed -n 's/.*Number of section headers: *0 (\([0-9][0-9]*\)).*/\1/p')
case "$count" in
''|*[!0-9]*) wrong "section count is not extended: $(readelf -hW merged.o 2>/dev/null | grep 'Number of section' | head -1)" ;;
esac
[ "$count" -gt 65280 ] || wrong "extended section count is $count"
right "merged $count sections"
