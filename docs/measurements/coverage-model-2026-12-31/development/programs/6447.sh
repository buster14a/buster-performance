# issue: 6447
# on: ld
# what: a discarded -g3 .debug_macro group's imports become zero, pointing at the first object's macros
. "$LIB"
printf '#define ANSWER 42\n' > h.h
printf '#include "h.h"\nint second(int x) { return x + ANSWER; }\n' > b.c
printf '#include "h.h"\nint second(int);\nint main(void) { return second(1) - ANSWER; }\n' > a.c
$GCC -g3 -c a.c -o a.o || unsure "gcc failed to compile a.c"
$GCC -g3 -c b.c -o b.o || unsure "gcc failed to compile b.c"
limited "$CLANG" -no-pie --ld-path="$LD" b.o a.o -o p > link.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s p ] || wrong "link failed, status $st: $(head -1 link.log | cut -c1-120)"
readelf --debug-dump=macro p > macros.txt 2> macros.log || wrong "readelf failed on .debug_macro"
grep -q 'DW_MACRO_import' macros.txt || wrong "no macro imports in output"
if grep -Eq 'DW_MACRO_import.*: (0|0x0+)[[:space:]]*$' macros.txt; then
    wrong "an import points at offset 0"
fi
right "all macro imports are nonzero"
