/* plain -c: each line is -Wtautological-constant-compare (on by default) in the full pipeline and clang */
_Bool g = 1 << 3;
_Bool z = 0 << 3;
struct S { int i; _Bool b; } s = { .b = 4 << 1 };
_Bool ret(void) { return 2 << 1; }
int take(_Bool);
int arg(void) { return take(1 << 2); }
void store(_Bool *p) { *p = 1 << 2; }
int negated(void) { return !(1 << 3); }
