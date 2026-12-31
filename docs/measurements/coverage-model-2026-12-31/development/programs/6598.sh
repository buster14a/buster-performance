# issue: 6598
# on: ld
# what: a partial link inserts an unwind terminator between two .eh_frame sections, losing a caller
. "$LIB"
cat > a.s <<'E'
.text
.globl pad
.type pad,@function
pad:
    movl $1, %eax
    ret
.size pad,.-pad
.section .eh_frame,"a",@progbits
.balign 8
.long 0x14
.long 0
.byte 1
.asciz "zR"
.byte 1
.byte 0x78
.byte 0x10
.byte 1
.byte 0x1b
.byte 0x0c, 0x07, 0x08
.byte 0x90, 0x01
.byte 0x00, 0x00
.long 0x18
.long 0x1c
.long 0
.reloc .-4, R_X86_64_PC32, pad
.long 6
.zero 12
.section .note.GNU-stack,"",@progbits
E
cat > b.s <<'E'
.text
.globl through
.type through,@function
through:
    subq $8, %rsp
    call observe
    addl $1, %eax
    addq $8, %rsp
    ret
.size through,.-through
.section .eh_frame,"a",@progbits
.balign 8
.long 0x14
.long 0
.byte 1
.asciz "zR"
.byte 1
.byte 0x78
.byte 0x10
.byte 1
.byte 0x1b
.byte 0x0c, 0x07, 0x08
.byte 0x90, 0x01
.byte 0x00, 0x00
.long 0x18
.long 0x1c
.long 0
.reloc .-4, R_X86_64_PC32, through
.long 17
.byte 0, 0x44, 0x0e, 0x10 # the frame is 8 bytes larger behind the first instruction
.zero 8
.section .note.GNU-stack,"",@progbits
E
cat > observe.c <<'E'
#include <stdint.h>
#include <stdio.h>
#include <unwind.h>
extern int through(void);
static _Unwind_Reason_Code visit(struct _Unwind_Context *c, void *p) {
    if (_Unwind_GetRegionStart(c) == (uintptr_t)through) *(int *)p = 1;
    return _URC_NO_REASON;
}
int observe(void) {
    int found = 0;
    _Unwind_Backtrace(visit, &found);
    return found;
}
int main(void) {
    int got = through();
    printf("through found = %d\n", got-1);
    return got != 2;
}
E
$CLANG -c a.s -o a.o || unsure "clang failed to assemble a.s"
$CLANG -c b.s -o b.o || unsure "clang failed to assemble b.s"
$CLANG -O2 -fno-optimize-sibling-calls -c observe.c -o observe.o || unsure "clang failed to compile observe.c"
limited "$LD" -r a.o b.o -o pair.o > partial.log 2>&1
st=$?
if [ $st -ne 0 ] || [ ! -s pair.o ]; then
    wrong "partial link failed, status $st: $(head -1 partial.log | cut -c1-120)"
fi
limited "$CLANG" -no-pie --ld-path="$LD" observe.o pair.o -o pair > link.log 2>&1
st=$?
if [ $st -ne 0 ] || [ ! -x pair ]; then
    wrong "final link failed, status $st: $(head -1 link.log | cut -c1-120)"
fi
limited ./pair > run.out 2>&1
st=$?
if [ $st -eq 0 ] && grep -q '^through found = 1$' run.out; then
    right "stack walk found through"
fi
wrong "$(tr '\n' ' ' < run.out | cut -c1-120), status $st"
