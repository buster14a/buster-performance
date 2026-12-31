# issue: 6641
# on: ld
# what: single-dash -emit-relocs and -exclude-libs=ALL are read as -e entry names
. "$LIB"
printf '.globl _start\n_start: mov $60, %%eax; xor %%edi, %%edi; syscall\n.section .note.GNU-stack,"",@progbits\n' > start.s
cat > hidden.c <<'E'
int hidden(void) {return 6;}
E
$CLANG -c start.s -o start.o || unsure "clang failed to assemble start.s"
$CLANG -c -fPIC hidden.c -o hidden.o || unsure "clang failed to compile hidden.c"
ar rcs libhide.a hidden.o || unsure "ar failed"
limited "$LD" -static -emit-relocs start.o -o sample > static.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s sample ] || wrong "-static -emit-relocs failed, status $st: $(head -1 static.log | cut -c1-120)"
limited "$LD" -shared -exclude-libs=ALL --whole-archive libhide.a -o output.so > shared.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s output.so ] || wrong "-exclude-libs=ALL failed, status $st: $(head -1 shared.log | cut -c1-120)"
right "both single-dash long options accepted"
