# issue: 6638
# on: ld
# what: --require-defined misses a global in an archive and accepts a local symbol
. "$LIB"
printf '.globl _start\n_start: mov $60, %%eax; xor %%edi, %%edi; syscall\n' > start.s
printf '.globl extra\nextra: ret\n' > extra.s
printf '.local extra\nextra: ret\n' > local.s
for unit in start extra local; do
    $CLANG -c "$unit.s" -o "$unit.o" || unsure "clang can't assemble $unit.s"
done
ar rcs extra.a extra.o || unsure "ar failed"
limited $LD -static --require-defined=extra start.o extra.a -o from_archive > archive.log 2>&1
st=$?
if [ $st -ne 0 ] && grep -qiE '(unknown (argument|option)|unrecognized option).*require-defined' archive.log; then
    right "this linker has no --require-defined option"
fi
[ $st -eq 0 ] || wrong "archive member was not pulled in, status $st: $(head -1 archive.log)"
nm from_archive > archive.nm 2>&1 || wrong "nm failed on archive link"
awk '$2 == "T" && $3 == "extra" { ok = 1 } END { exit !ok }' archive.nm || wrong "archive does not define global extra"
limited $LD -static --require-defined=extra start.o local.o -o from_local > local.log 2>&1
st=$?
if [ $st -eq 0 ]; then
    wrong "a local symbol satisfied --require-defined"
elif [ $st -ge 124 ]; then
    wrong "local-symbol link crashed or timed out, status $st"
fi
limited $LD -static --require-defined=extra start.o extra.o -o from_object > object.log 2>&1
st=$?
[ $st -eq 0 ] || wrong "global object definition failed, status $st: $(head -1 object.log)"
nm from_object > object.nm 2>&1 || wrong "nm failed on object link"
awk '$2 == "T" && $3 == "extra" { ok = 1 } END { exit !ok }' object.nm || wrong "object link does not define global extra"
right "archive and object globals satisfy it and a local symbol does not"
