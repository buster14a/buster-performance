# issue: 7012
# on: ld
# what: --image-base 0x401000 misaligns an 8 KiB .text and breaks PT_LOAD congruence
. "$LIB"
cat > align.s <<'E'
.text
.p2align 13
.globl _start
_start:
    lea _start(%rip), %rdi
    shr $12, %rdi
    and $1, %edi
    mov $60, %eax
    syscall
E
$CLANG -c align.s -o align.o || unsure "clang failed to assemble align.s"
limited "$LD" --image-base 0x401000 -o probe align.o > link.log 2>&1
st=$?
[ $st -eq 0 ] && [ -x probe ] || wrong "link failed, status $st: $(head -1 link.log | cut -c1-120)"
limited ./probe > run.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "probe exited $st: $(head -1 run.log | cut -c1-120)"
right "probe exits 0"
