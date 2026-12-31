# issue: 6302
# on: cc
# what: unary plus and ?: of a narrow unsigned bit-field are not promoted to int in an unevaluated operand
. "$LIB"
cat > a.c <<'E'
int printf(const char*, ...);
struct { unsigned m : 5; } s;
int main(void) { __typeof__(+s.m) v = -1; printf("%d %d %ld\n", _Generic(+s.m, int: 7, unsigned: 8), _Generic(1 ? s.m : s.m, int: 7, unsigned: 8), (long)v); return 0; }
E
same a.c
