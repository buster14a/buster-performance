# issue: 6256
# on: O2
# what: __builtin_floor/ceil of an integer or long double give wrong values, and __builtin_ctz of a complex object crashes
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
int main(void)
{
    int i = -70000;
    long double e = 5.25L;
    _Complex double z = 8.0;
    printf("%.17g %.17g %.17g %.17g %d\n", __builtin_floor(i), __builtin_ceil(i), __builtin_floor(e), __builtin_ceil(e), __builtin_ctz(z));
    return 0;
}
E
same a.c
