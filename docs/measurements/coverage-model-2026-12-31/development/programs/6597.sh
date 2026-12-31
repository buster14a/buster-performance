# issue: 6597
# on: ld
# what: final linking a -r object with many CIEs rereads .eh_frame quadratically
. "$LIB"
LIMIT=30
cat > leaf.s <<'E'
.text
.type leaf,@function
leaf:
    .cfi_startproc
    movl $3, %eax
    ret
    .cfi_endproc
.size leaf,.-leaf
.section .note.GNU-stack,"",@progbits
E
cat > entry.s <<'E'
.text
.globl _start
_start:
    xorl %edi,%edi
    movl $60,%eax
    syscall
.section .note.GNU-stack,"",@progbits
E
$CLANG -c leaf.s -o leaf.o || unsure "clang failed to assemble leaf.s"
$CLANG -c entry.s -o entry.o || unsure "clang failed to assemble entry.s"
n=16384
objects=()
for ((i = 0; i < 2 * n; i += 1)); do
    objects+=("leaf.o")
done
limited "$LD" -r -o partial_n.o "${objects[@]:0:n}" > partial_n.log 2>&1 || wrong "partial link of $n failed: $(head -1 partial_n.log | cut -c1-120)"
limited "$LD" -r -o partial_2n.o "${objects[@]}" > partial_2n.log 2>&1 || wrong "partial link of $((2 * n)) failed: $(head -1 partial_2n.log | cut -c1-120)"
run_timed() {
    out=$1
    partial=$2
    { TIMEFORMAT=%U; time limited "$LD" -static entry.o "$partial" -o "$out" > "$out.log" 2>&1; } 2> "$out.time"
    st=$?
    if [ $st -ge 124 ]; then
        wrong "link of $out timed out or crashed, status $st"
    fi
    if [ $st -ne 0 ] || [ ! -s "$out" ]; then
        wrong "link of $out failed, status $st: $(head -1 "$out.log" | cut -c1-120)"
    fi
}
run_timed out_n partial_n.o
run_timed out_2n partial_2n.o
t1=$(tr -d '\r\n' < out_n.time)
t2=$(tr -d '\r\n' < out_2n.time)
if awk -v a="$t1" -v b="$t2" 'BEGIN { exit !(b > 0.3 && b > 3 * a) }'; then
    wrong "size $n took ${t1}s of user time, size $((2 * n)) took ${t2}s"
fi
right "size $n took ${t1}s, size $((2 * n)) took ${t2}s"
