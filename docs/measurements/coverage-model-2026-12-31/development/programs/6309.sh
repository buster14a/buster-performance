# issue: 6309
# on: ld
# what: a scripted link using __start_/__stop_ of an orphan section corrupts output section and symbol names
. "$LIB"
cat > q.c <<'E'
__attribute__((section("sec1"), used)) int v[3] = {5, 6, 7};
extern int __start_sec1[], __stop_sec1[];
int zero_name_after_the_bounds;
void _start(void) { __asm__ volatile("syscall" :: "a"(60), "D"((int)(__stop_sec1 - __start_sec1) + 39)); }
E
cat > q.lds <<'E'
SECTIONS { . = 0x08048000; .text : { *(.text) } .data : { *(.data) } .bss : { *(.bss) } }
E
$CLANG -O1 -ffreestanding -fno-pic -c q.c -o q.o || unsure "clang failed to compile q.c"
limited "$LD" -static -T q.lds q.o -o q > link.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s q ] || wrong "scripted link failed, status $st: $(head -1 link.log | cut -c1-120)"
readelf -SW q > sections.txt 2> sections.log || wrong "readelf failed on output sections"
grep -qE '\] +\.text +' sections.txt || wrong "no section named .text"
grep -qE '\] +sec1 +' sections.txt || wrong "no section named sec1"
grep -qE '\] +\.bss +' sections.txt || wrong "no section named .bss"
grep -qE '\] +\.symtab +' sections.txt || wrong "no section named .symtab"
readelf -sW q > symbols.txt 2> symbols.log || wrong "readelf failed on output symbols"
for sym in _start zero_name_after_the_bounds __start_sec1 __stop_sec1 v; do
    grep -qE "[[:space:]]${sym}$" symbols.txt || wrong "missing symbol $sym"
done
right "section and symbol names are intact"
