# issue: 6408
# on: ld
# what: an unversioned reference binds to a definition that has only a hidden version
. "$LIB"
cat > def.c <<'E'
int old_impl(void) { return 42; }
__asm__(".symver old_impl, only_old@V1");
E
cat > ref.c <<'E'
int only_old(void);
int use(void) { return only_old(); }
E
printf 'V1 { global: only_old; local: *; };\n' > v.map
$CLANG -O0 -fPIC -c def.c -o def.o || unsure "clang failed to compile def.c"
$CLANG -O0 -fPIC -c ref.c -o ref.o || unsure "clang failed to compile ref.c"
limited "$LD" -shared --version-script=v.map def.o ref.o -o both.so > shared.log 2>&1
st=$?
[ $st -eq 0 ] && [ -s both.so ] || wrong "shared link failed, status $st: $(head -1 shared.log | cut -c1-120)"
readelf --dyn-syms -W both.so > dyn.txt 2> dyn.log || wrong "readelf failed on shared output"
awk '$7 == "UND" && $8 == "only_old" { found = 1 } END { exit !found }' dyn.txt || wrong "only_old is not undefined in .dynsym"
awk '$7 != "UND" && $8 == "only_old" { found = 1 } END { exit !found }' dyn.txt && wrong "only_old is defined in .dynsym"
limited "$LD" -shared -z defs --version-script=v.map def.o ref.o -o bothz.so > zdefs.log 2>&1
st=$?
if [ $st -eq 0 ]; then
    wrong "-z defs accepted the unversioned reference"
fi
[ $st -lt 124 ] || wrong "-z defs crashed or timed out, status $st"
right "only_old stays undefined and -z defs refuses it"
