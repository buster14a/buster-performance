# issue: 6287
# on: cc
# what: an unsigned bit-field narrower than int divides as unsigned when its value goes through the frame
. "$LIB"
cat > a.c <<'E'
int printf(const char*, ...);
static struct { unsigned m : 20; } s;
int f(void) { int a = 1, b = 1, c = 1, d = 1, e = 1; return e + (d + (c + (b + (a / (s.m + (-1)))))); }
int g(int a, int b, int c, int d, int e) { return e + (d + (c + (b + (a / (s.m - 1))))); }
int main(void) { printf("%d %d\n", f(), g(1, 1, 1, 1, 1)); return 0; }
E
same a.c
