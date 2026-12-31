# issue: 6995
# on: ld
# what: -r -T refuses '.' around an empty list section instead of defining both list bounds at 0
. "$LIB"
printf '.globl f\nf: ret\n' > a.s
$CLANG -c a.s -o a.o || unsure "clang can't assemble a.s"
cat > list.ld <<'E'
SECTIONS { .text : { *(.text) } .list : { __start_list = .; *(.list) __stop_list = .; } }
E
limited $LD -r -T list.ld a.o -o b.o > ld.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "link failed with status $st: $(head -1 ld.log)"
readelf -sW b.o > syms.txt 2>&1 || wrong "readelf failed on b.o"
awk '$8 == "__start_list" || $8 == "__stop_list" { seen[$8] = ($2 ~ /^0+$/ && $7 != "UND") } END { exit !(seen["__start_list"] && seen["__stop_list"]) }' syms.txt || wrong "list bounds are not both defined at 0"
right "links with __start_list and __stop_list at 0"
