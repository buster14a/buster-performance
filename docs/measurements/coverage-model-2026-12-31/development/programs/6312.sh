# issue: 6312
# on: ld
# what: the daemon gives a later line without -dynamic-linker the interpreter that an earlier line named
. "$LIB"
cat > value.c <<'E'
int value(void) { return 1; }
E
cat > main.c <<'E'
int value(void);
void _start(void) {}
int main(void) { return value(); }
E
$CLANG -shared -fPIC value.c -o value.so || unsure "clang can't build value.so"
$CLANG -fPIE -c main.c -o main.o || unsure "clang can't compile main.c"
sock="$PWD/sock"
rm -f "$sock"
"$LD" --daemon --socket "$sock" > daemon.log 2>&1 &
dpid=$!
cleanup() {
    if [ -S "$sock" ]; then
        LIMIT=5 limited env BUSTER_LD_SOCKET="$sock" "$LD" --stop >/dev/null 2>&1
    fi
    kill -9 "$dpid" 2>/dev/null
    wait "$dpid" 2>/dev/null
}
trap cleanup EXIT
i=0
while [ ! -S "$sock" ] && [ $i -lt 50 ]; do
    kill -0 "$dpid" 2>/dev/null || break
    sleep 0.1
    i=$((i + 1))
done
run_link() {
    out=$1
    shift
    if [ -S "$sock" ]; then
        limited env BUSTER_LD_SOCKET="$sock" "$LD" -pie main.o value.so "$@" -o "$out" > "$out.log" 2>&1
    else
        limited env -u BUSTER_LD_SOCKET "$LD" -pie main.o value.so "$@" -o "$out" > "$out.log" 2>&1
    fi
}
run_link one -dynamic-linker /lib/given.so
st=$?
[ $st -eq 0 ] || wrong "first link failed with status $st: $(head -1 one.log)"
run_link two
st=$?
[ $st -eq 0 ] || wrong "second link failed with status $st: $(head -1 two.log)"
limited env -u BUSTER_LD_SOCKET "$LD" -pie main.o value.so -o fresh > fresh.log 2>&1 # without the daemon
st=$?
[ $st -eq 0 ] || wrong "fresh link failed with status $st: $(head -1 fresh.log)"
interp() {
    readelf -lW "$1" | sed -n 's/.*Requesting program interpreter: \(.*\)]/\1/p' | head -1
}
i1=$(interp one)
i2=$(interp two)
ifresh=$(interp fresh)
[ "$i1" = "/lib/given.so" ] || wrong "first link's interpreter is '$i1'"
[ "$i2" = "$ifresh" ] || wrong "later line got '$i2' while a fresh link gets '$ifresh'"
right "later line keeps the fresh interpreter '$i2'"
