# issue: 6640
# on: ld
# what: --exclude-libs exports a symbol for a colon list and rejects a long comma list
. "$LIB"
printf 'int hidden(void) {return 6;}\n' > hidden.c
$CLANG -c -fPIC hidden.c -o hidden.o || unsure "clang can't compile hidden.c"
ar rcs libhide.a hidden.o || unsure "ar failed"
for libs in 'a.a:libhide.a' 'a.a,libhide.a' 'a,b,c,d,e,f,g,h,i,j,k,l,m,libhide.a'; do
    limited $LD -shared --exclude-libs="$libs" --whole-archive libhide.a -o output.so > ld.log 2>&1
    st=$?
    [ $st -eq 0 ] || wrong "link failed for --exclude-libs=$libs, status $st: $(head -1 ld.log)"
    nm -D --defined-only output.so > dyn.txt 2>&1 || wrong "nm failed on output.so"
    if awk '$3 == "hidden" { found = 1 } END { exit !found }' dyn.txt; then
        wrong "--exclude-libs=$libs still exported hidden"
    fi
done
right "all three --exclude-libs list forms hide hidden"
