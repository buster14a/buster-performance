# issue: 6587
# on: cc O2
# what: an initializer replacing a tentative TLS declaration leaves the old .tbss size allocated
. "$LIB"
cat > t.c <<'E'
_Thread_local int a[16384];
_Thread_local int a[16384]={1};
E
limited $T -std=c17 -c t.c -o t.o > ours.log 2>&1 || wrong "compile failed: $(head -1 ours.log)"
[ -s t.o ] || wrong "no object"
if readelf -SW t.o | awk '{ sub(/^[^]]*\] /, ""); if ($1 ~ /^\.tbss/) { if ($5 ~ /[1-9A-Fa-f]/) bad=1 } } END { exit bad ? 0 : 1 }'; then
    wrong "object has nonzero .tbss beside the initialized TLS data"
fi
right "no nonzero .tbss space"
