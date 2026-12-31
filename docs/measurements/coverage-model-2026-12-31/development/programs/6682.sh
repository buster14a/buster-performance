# issue: 6682
# on: ld
# what: two equal absolute definitions of one name are refused
. "$LIB"
cat > start.s <<'E'
.globl _start
_start: mov $60, %eax; xor %edi, %edi; syscall
E
cat > k1.s <<'E'
.globl k
.set k, 42
E
cp k1.s k2.s
cat > k3.s <<'E'
.globl k
.set k, 43
E
for unit in start k1 k2 k3; do
    $CLANG -c "$unit.s" -o "$unit.o" || unsure "clang can't assemble $unit.s"
done
limited $LD -static start.o k1.o k2.o -o equal.out > equal.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "equal absolute definitions failed with status $st: $(head -1 equal.log)"
limited $LD -static start.o k1.o k3.o -o diff.out > diff.log 2>&1
st=$?
if [ $st -eq 0 ]; then
    wrong "different absolute definitions were accepted"
elif [ $st -ge 124 ]; then
    wrong "different absolute definitions crashed or timed out, status $st"
fi
right "equal definitions link and different ones are refused"
