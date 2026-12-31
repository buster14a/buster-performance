# issue: 6955
# on: cc O2
# what: a packed struct with an unaligned float _Complex member is taken from registers, not from memory
. "$LIB"
cat > a.c <<'E'
struct __attribute__((packed)) S { char tag; float _Complex z; };
int tag(struct S s, int tail);
#ifdef CALLER
int main(void) { struct S s = { 7, 0 }; return tag(s, 11); }
#else
int tag(struct S s, int tail) { return s.tag; }
#endif
E
for reference in $CLANG $GCC; do
    $reference -w -DCALLER -c a.c -o caller.o || unsure "$reference refuses it"
    $CLANG -w -c a.c -o callee.o && $CLANG caller.o callee.o -o ref && ./ref
    [ $? -eq 7 ] || unsure "$reference's caller and clang's callee don't give 7"
    limited $T -c a.c -o ours.o > log 2>&1 || wrong "refused or crashed: $(head -1 log)"
    $CLANG caller.o ours.o -o t || wrong "doesn't link"
    limited ./t
    st=$?
    [ $st -eq 7 ] || wrong "$reference's caller and our callee give $st instead of 7"
done
right "7 with both callers"
