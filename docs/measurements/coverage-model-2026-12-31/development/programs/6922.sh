# issue: 6922
# on: ld
# what: scripted 32-bit high symbols, scripted --emit-relocs, and logical operators in a -r script are refused
. "$LIB"
cat > hi.s <<'E'
.globl _start
.globl abs32_hi
.set abs32_hi, 0x80001234
.text
_start: ret
.section .note.GNU-stack,"",@progbits
E
cat > hi.lds <<'E'
SECTIONS { . = 0x08048000; .text : { *(.text) } }
E
cat > emit.s <<'E'
.globl _start
.text
_start: lea .Lval(%rip), %rax; ret
.data
.Lval: .long 42
.section .note.GNU-stack,"",@progbits
E
cat > emit.lds <<'E'
SECTIONS { . = 0x400000; .text : { *(.text) } .data : { *(.data) } }
E
cat > logic.s <<'E'
.text
.globl f
f: .byte 0,0,0,0,0,0
.section .note.GNU-stack,"",@progbits
E
cat > logic.lds <<'E'
SECTIONS {
  .text 0 : { t_beg = .; *(.text) t_end = .; }
}
size = t_end - t_beg;
ASSERT(size == 6 && t_end, "and")
ASSERT(t_beg || t_end, "or")
ASSERT(!t_beg && !!t_end, "not")
E
$CLANG -m32 -c hi.s -o hi.o || unsure "clang failed to assemble 32-bit input"
$CLANG -c emit.s -o emit.o || unsure "clang failed to assemble emit input"
$CLANG -c logic.s -o logic.o || unsure "clang failed to assemble -r input"
limited "$LD" -m elf_i386 -static -T hi.lds hi.o -o hi.out > hi.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s hi.out ] || wrong "32-bit high symbol refused, status $st: $(head -1 hi.log | cut -c1-120)"
limited "$LD" -static --emit-relocs -T emit.lds emit.o -o emit.out > emit.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s emit.out ] || wrong "scripted --emit-relocs refused, status $st: $(head -1 emit.log | cut -c1-120)"
limited "$LD" -r -T logic.lds logic.o -o logic.out > logic.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s logic.out ] || wrong "logical operator in -r script refused, status $st: $(head -1 logic.log | cut -c1-120)"
right "all three scripted links accepted"
