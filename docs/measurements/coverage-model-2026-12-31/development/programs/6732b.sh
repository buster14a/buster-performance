# issue: 6732
# on: O2
# what: a malformed prototype at file scope that a later definition replaces has no message
. "$LIB"
cat > a.c <<'E'
long* moved();
long* moved(long, * long);
long f(long* p) { return *moved(p, 1); }
long* moved(long* p, long n) { return p + n; }
E
diagnosed a.c
