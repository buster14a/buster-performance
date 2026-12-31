# issue: 6295
# on: O2
# what: GNU case-range bounds are converted to the switch type before the range is compared
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int f(int x) { switch (x) { case 0 ... 0x8000000000000001: return 1; default: return 0; } }
int g(unsigned long x) { switch (x) { case 5 ... 0xffffffffffffffff: return 1; default: return 0; } }
int main(void) { printf("%d %d\n", f(1), g(7)); return 0; }
E
same a.c
