# issue: 6974
# on: ld
# what: a shared link with a script naming absent .gnu.version sections is refused
. "$LIB"
cat > a.c <<'E'
int f(void){return 1;}
E
$CLANG -fPIC -c a.c -o a.o || unsure "clang failed to compile"
printf '{global: *;};\n' > v.map
cat > t.ld <<'E'
SECTIONS { . = SIZEOF_HEADERS; .hash : {*(.hash)} .dynsym : { *(.dynsym) } .dynstr : { *(.dynstr) } .gnu.version : { *(.gnu.version) } .gnu.version_d : { *(.gnu.version_d) } .text : { *(.text*) } . = ALIGN(4096); .data : { *(.data*) } .dynamic : { *(.dynamic) } }
E
limited "$LD" -shared -T t.ld --version-script=v.map a.o -o h.so > link.log 2>&1
st=$?
if [ $st -eq 0 ] && [ -s h.so ]; then
    right "shared link accepted"
fi
wrong "shared link failed, status $st: $(head -1 link.log | cut -c1-120)"
