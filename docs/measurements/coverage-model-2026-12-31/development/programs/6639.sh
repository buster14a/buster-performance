# issue: 6639
# on: ld
# what: --dynamic-list does not make one function preemptible inside a shared library
. "$LIB"
cat > lib.c <<'E'
int first(void) { return 1; }
int second(void) { return 2; }
int check(void) { return first() + second(); }
E
cat > main.c <<'E'
int first(void) { return 10; }
int second(void) { return 20; }
extern int check(void);
int main(void) { return check(); }
E
printf '{ first; };\n' > exports
$CLANG -O0 -fPIC -c lib.c -o lib.o || unsure "clang failed to compile lib.c"
$CLANG -O0 -fno-pie -c main.c -o main.o || unsure "clang failed to compile main.c"
check_mode() {
    flag=$1
    label=$2
    rm -f test.so check
    limited "$LD" -shared $flag --dynamic-list=exports lib.o -o test.so > link.log 2>&1 || wrong "$label: shared link failed: $(head -1 link.log | cut -c1-120)"
    $CLANG -no-pie -rdynamic main.o ./test.so -o check > exe.log 2>&1 || wrong "$label: executable link failed: $(head -1 exe.log | cut -c1-120)"
    limited ./check > run.out 2>&1
    st=$?
    [ $st -eq 12 ] || wrong "$label: returned $st instead of 12"
}
check_mode "" "without -Bsymbolic-functions"
check_mode -Bsymbolic-functions "with -Bsymbolic-functions"
right "returns 12 in both modes"
