# issue: 6947
# on: ld
# what: script-defined symbols are absent from .dynsym and a scripted shared link has no PT_DYNAMIC
. "$LIB"
printf '.data\n.globl d\nd: .quad 1\n' > a.s
$CLANG -c a.s -o a.o || unsure "clang can't assemble a.s"
cat > s.ld <<'E'
SECTIONS { . = SIZEOF_HEADERS; .dynsym : {*(.dynsym)} .dynstr : {*(.dynstr)} .hash : {*(.hash)}
  .text : {*(.text*)} . = ALIGN(4096); .data : { in = .; *(.data*) } .dynamic : {*(.dynamic)} five = 5; }
E
limited $LD -shared -T s.ld a.o -o x.so > ld.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "link failed with status $st: $(head -1 ld.log)"
readelf -lW x.so > phdr.txt 2>&1 || wrong "readelf can't read x.so"
awk '$1 == "DYNAMIC" { found = 1 } END { exit !found }' phdr.txt || wrong "no PT_DYNAMIC segment"
readelf --dyn-syms -W x.so > dyn.txt 2>&1 || wrong "readelf can't read dynsym"
awk '$8 == "five" { f = ($7 == "ABS" && $2 ~ /^0*5$/) } $8 == "in" { i = ($7 != "UND") } END { exit !(f && i) }' dyn.txt || wrong "five (ABS 5) and in are not both defined in .dynsym"
right "script symbols are exported and PT_DYNAMIC is present"
