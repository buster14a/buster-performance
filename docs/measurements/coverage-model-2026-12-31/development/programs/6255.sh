# issue: 6255
# on: cc O2
# what: a store to a bit-field rewrites the members beside it, which another thread may store to
. "$LIB"
cat > a.c <<'E'
struct S { unsigned char a; unsigned b : 4; unsigned char c; };
void put(struct S* p, unsigned v) { p->b = v; }
E
# The report's program needs a race to show. The width of the store shows it every time: a and c are their own memory locations (C17 3.14),
# so nothing wider than a byte may be written through p.
limited $T -c a.c -o a.o > log 2>&1 || wrong "refused or crashed: $(head -1 log)"
objdump -d --no-show-raw-insn a.o > dis || unsure "objdump fails"
wide=$(grep -E '[[:space:]]mov[lq]?[[:space:]]+%[er]?[a-z0-9]+d?,(0x[0-9a-f]+)?\(%r[a-z0-9]+\)' dis | grep -vE '%[a-d]l,|%[sd]il,|%r[0-9]+b,|\(%r[bs]p\)' | head -1)
[ -z "$wide" ] || wrong "stores more than the field's byte: $wide"
right "stores one byte"
