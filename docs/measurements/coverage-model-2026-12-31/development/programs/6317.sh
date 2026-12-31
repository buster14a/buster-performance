# issue: 6317
# on: O2
# what: _Atomic of a function pointer type in a function is treated as an int
. "$LIB"
cat > a.c <<'E'
long twice(long x) { return x * 2; }
long a(long x) { _Atomic(long (*)(long)) f = twice; return f(x); }
int main(void) { return a(1L << 40) != 2199023255552L; }
E
same a.c
