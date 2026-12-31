# issue: 6921
# on: ld
# what: .dynsym truncates a 64-bit absolute symbol value to 32 bits
. "$LIB"
cat > b.s <<'E'
.globl big
big = 0x123456789abc
E
cat > l.s <<'E'
.text
.globl get
get: movq big@GOTPCREL(%rip), %rax
ret
E
$CLANG -c b.s -o b.o || unsure "clang can't assemble b.s"
$CLANG -c l.s -o l.o || unsure "clang can't assemble l.s"
limited $LD -shared l.o b.o -o libl.so > ld.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "link failed with status $st: $(head -1 ld.log)"
readelf --dyn-syms -W libl.so > dyn.txt 2>&1 || wrong "readelf failed on libl.so"
awk '$8 == "big" { ok = ($2 ~ /^0*123456789abc$/) } END { exit !ok }' dyn.txt || wrong "big is not 0x123456789abc in .dynsym"
right "big is 0x123456789abc in .dynsym"
