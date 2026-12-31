# issue: 6627
# on: ld
# what: --gc-sections counts copy relocations for references in dropped sections
. "$LIB"
cat > lib.c <<'E'
__attribute__((visibility("protected"))) int hidden_away = 5;
int copied = 6;
E
cat > c.c <<'E'
extern int hidden_away, copied;
int unused(void) { return hidden_away; }
int also_unused(void) { return copied; }
int main(void) { return 0; }
E
cat > c2.c <<'E'
extern int copied;
int also_unused(void) { return copied; }
int main(void) { return 0; }
E
$CLANG -O1 -fPIC -shared lib.c -o liblib.so || unsure "clang failed to build liblib.so"
$CLANG -O1 -fno-pie -ffunction-sections -c c.c -o c.o || unsure "clang failed to compile c.c"
$CLANG -O1 -fno-pie -ffunction-sections -c c2.c -o c2.o || unsure "clang failed to compile c2.c"
check_gc() {
    obj=$1
    label=$2
    out=$3
    limited "$CLANG" -no-pie -Wl,--gc-sections --ld-path="$LD" "$obj" ./liblib.so -o "$out" > "$out.log" 2>&1
    st=$?
    [ $st -eq 0 ] && [ -s "$out" ] || wrong "$label: link failed, status $st: $(head -1 "$out.log" | cut -c1-120)"
    if readelf -rW "$out" | grep -q 'R_X86_64_COPY'; then
        wrong "$label: emitted a copy relocation"
    fi
    limited "./$out" >/dev/null 2>&1
    st=$?
    [ $st -eq 0 ] || wrong "$label: program returned $st"
}
check_gc c.o "dropped protected and copied references" gc1
check_gc c2.o "dropped copied reference" gc2
right "both --gc-sections links succeed without copy relocations"
