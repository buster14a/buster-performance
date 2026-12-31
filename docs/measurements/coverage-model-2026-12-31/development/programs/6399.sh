# issue: 6399
# on: ld
# what: -r with -T gives a script-defined absolute symbol the value 0 instead of its assigned value
. "$LIB"
printf 'extern int plain[]; int* p = plain;\n' > a.c
$CLANG -c a.c -o a.o || unsure "clang can't compile a.c"
cat > r.lds <<'E'
SECTIONS { .text 0 : { *(.text) } plain = 0x1000; }
E
limited $LD -r -T r.lds a.o -o r.o > ld.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "link failed with status $st: $(head -1 ld.log)"
readelf -sW r.o > syms.txt 2>&1 || wrong "readelf failed on r.o"
awk '$8 == "plain" { ok = ($2 ~ /^0*1000$/ && $7 == "ABS") } END { exit !ok }' syms.txt || wrong "plain is not ABS 0x1000"
right "plain is ABS 0x1000"
