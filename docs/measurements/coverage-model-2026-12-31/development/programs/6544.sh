# issue: 6544
# on: ld
# what: --gc-sections drops a section referred to only by an R_X86_64_NONE relocation
. "$LIB"
cat > a.s <<'E'
.section .text._start,"ax",@progbits
.globl _start
_start: .reloc ., R_X86_64_NONE, held
 ret
.section .text.held,"ax",@progbits
.globl held
held: ret
E
$CLANG -c a.s -o a.o || unsure "clang can't assemble a.s"
limited $LD -static --gc-sections a.o -o out > ld.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "link failed with status $st: $(head -1 ld.log)"
nm out > syms.txt 2>&1 || wrong "nm failed on out"
awk '$3 == "held" && ($2 == "T" || $2 == "t") { ok = 1 } END { exit !ok }' syms.txt || wrong "held was dropped"
right "held is kept by the R_X86_64_NONE relocation"
