# issue: 6308
# on: ld
# what: a 32-bit scripted link of PIC code reading the GOT silently writes a crashing program
. "$LIB"
cat > a.c <<'E'
int v = 42; extern int w; int w = 1;
void _start(void) { __asm__ volatile("int $0x80" :: "a"(1), "b"(w + v - 1)); }
E
cat > m.lds <<'E'
SECTIONS { . = 0x08048000; .text : { *(.text .text.*) } .data : { *(.data .data.*) } }
E
$CLANG -m32 -O1 -ffreestanding -fpic -c a.c -o a.o || unsure "clang can't compile 32-bit a.c"
limited $LD -m elf_i386 -static -T m.lds a.o -o a > link.log 2>&1
st=$?
if [ $st -eq 124 ] || [ $st -ge 128 ]; then
    wrong "link crashed or timed out, status $st"
elif [ $st -ne 0 ]; then
    [ -s link.log ] || wrong "link failed silently, status $st"
    right "refused the scripted 32-bit GOT relocation"
fi
limited ./a > run.log 2>&1
st=$?
[ $st -eq 42 ] && right "program exits with 42"
readelf -SW a > secs.txt 2>&1 || wrong "program exited with status $st and readelf failed"
if sed 's/\[[^]]*\]//' secs.txt | awk '$1 ~ /^\.got/ && $2 == "PROGBITS" && $5 !~ /^0+$/ { ok = 1 } END { exit !ok }'; then
    right "output has a GOT section (runner exited with status $st)"
fi
wrong "program exited with status $st and the output has no GOT"
