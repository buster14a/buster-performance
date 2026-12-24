// Planted cases for wf_call_facts (buster#5689). Every function that the counter should or shouldn't believe has a line in expected.txt.
typedef unsigned long u64;
typedef struct S8 { const char* str; u64 size; } S8;
typedef struct Two { int a; int b; } Two;
#define NI __attribute__((noinline))
extern int ext(int);
extern int sink_i;
extern int* sink_p;
int data_a[4], data_b[4];
static NI int cb_one(int x) { return ext(x) + 1; }
static NI int cb_two(int x) { return ext(x) + 2; }

// constants
static NI int same_const(int x, int flag) { if (flag) { ext(x); ext(x + 1); return ext(x + 2); } return ext(x); }
static NI int not_const(int x, int flag) { if (flag) { ext(x); ext(x + 1); return ext(x + 2); } return ext(x); }
static NI int once(int x, int flag) { if (flag == 3) { return ext(x); } return ext(x + 9); }
static NI int narrow(int x, unsigned char c) { return c == 200 ? ext(x) : ext(x + 1); }
static NI int negative(int x, int c) { return c < 0 ? ext(x) : ext(x + 1); }
static NI double same_float(double x, double k) { return x * k + ext(1); }
// callbacks
static NI int callback(int x, int (*f)(int)) { return f(x) + f(x + 1); }
static NI int callbacks_two(int x, int (*f)(int)) { return f(x) + f(x + 1); }
static NI int callback_ext(int x, int (*f)(int)) { return f(x); }
// data addresses, null and non-null
static NI int same_data(int x, int* p) { return p == 0 ? ext(x) : p[1] + ext(x + 1); }
static NI int some_data(int x, int* p) { return p == 0 ? ext(x) : p[1] + ext(x + 1); }
static NI int maybe_null(int x, int* p) { return p == 0 ? ext(x) : p[1] + ext(x + 1); }
static NI int always_null(int x, int* p) { return p == 0 ? ext(x) : p[1] + ext(x + 1); }
// small sets and ranges
static NI int few(int x, int k) { switch (k) { case 1: return ext(x); case 2: return ext(x + 2); case 3: return ext(x + 3); case 4: return ext(x + 4); case 5: return ext(x + 5); case 6: return ext(x + 6); default: return ext(x + 9); } }
static NI int byte_range(int x, int k) { if (k > 255) { return ext(x); } return ext(k); }
// who may be believed
static NI int taken(int x, int flag) { return flag ? ext(x) : ext(x + 1); }
int (*table_of[1])(int, int) = { taken };
static NI int named(int x, int flag) { return flag ? ext(x) : ext(x + 1); }
int global_fn(int x, int flag) { return flag ? ext(x) : ext(x + 1); }
static NI int variadic(int x, int flag, ...) { return flag ? ext(x) : ext(x + 1); }
static NI int dead_caller(int x) { return x; }
static NI int never_called(int x) { return dead_caller(x) + global_fn(x, 1); }
// recursion: passes its own parameter on, another one, and a pair
static NI int recursive_same(int n, int flag) { if (n == 0) { return flag ? ext(1) : ext(2); } return recursive_same(n - 1, flag) + 1; }
static NI int recursive_other(int n, int flag) { if (n == 0) { return flag ? ext(1) : ext(2); } return recursive_other(n - 1, !flag) + 1; }
static NI int odd(int n, int flag);
static NI int even(int n, int flag) { return n == 0 ? flag : odd(n - 1, flag) + ext(3); }
static NI int odd(int n, int flag) { return n == 0 ? !flag : even(n - 1, flag) + ext(4); }
// through a chain: only an analysis of the caller sees it
static NI int leaf(int x, int flag) { return flag ? ext(x) : ext(x + 1); }
static NI int middle(int x, int flag) { return leaf(x, flag) + leaf(x + 1, flag) + ext(5); }
// a call that never runs once the constant is known
static NI int behind(int x, int k) { return k ? ext(x) : ext(x + 1); }
static NI int guard(int x, int on) { return on ? behind(x, 1) : behind(x, 0); }
// results
static NI int ret_const(int x) { ext(x); return 7; }
static NI int* ret_nonnull(int x) { return x ? data_a : data_b; }
static NI int ret_two(int x) { return x ? 1 : 0; }
static NI int* ret_maybe(int x) { return x ? data_a : 0; }
static NI int ret_early(int x) { if (x) { return 5; } ext(1); return 6; }
// signed and unsigned: the wrong one would leave the three calls and drop the one
static NI int below(int x, int c) { if (c < 0) { return ext(x); } ext(x + 1); ext(x + 2); return ext(x + 3); }
static NI int below_unsigned(int x, unsigned c) { if (c < 1u) { return ext(x); } ext(x + 1); ext(x + 2); return ext(x + 3); }
// structures
static NI int by_value(S8 s, int x) { return s.size == 5 ? ext(x) : ext(x + 1) + s.str[0]; }
static NI int two_ints(Two t, int x) { return t.b == 9 ? ext(x) : ext(x + 1) + t.a; }
// in a loop: 2 loops deep
static NI int loops(int n, int flag) { int r = 0; for (int i = 0; i < n; i++) { for (int j = 0; j < n; j++) { if (flag) { r += ext(j); } else { r += ext(i); } } } return r; }

int user(int x, int* p, unsigned char u, char* s)
{
    int r = same_const(x, 0) + same_const(x + 1, 0) + same_const(x + 2, 0);
    r += not_const(x, 0) + not_const(x + 1, 1) + not_const(x + 1, x);
    r += once(x, 4) + narrow(x, 200) + narrow(x + 1, 200) + negative(x, -5) + negative(r, -5);
    r += (int)same_float(x, 2.5) + (int)same_float(r, 2.5);
    r += callback(x, cb_one) + callback(r, cb_one) + callbacks_two(x, cb_one) + callbacks_two(x, cb_two) + callback_ext(x, ext) + callback_ext(r, ext);
    r += same_data(x, data_a) + same_data(r, data_a);
    int local[2] = { x, x };
    r += some_data(x, data_a) + some_data(r, data_b + 1) + some_data(r, local);
    r += maybe_null(x, data_a) + maybe_null(x, p) + always_null(x, 0) + always_null(r, 0);
    r += few(x, 1) + few(r, 2) + few(r + 1, 3) + byte_range(x, u) + byte_range(r, 7);
    r += taken(x, 0) + taken(r, 0) + named(x, 0) + named(r, 0) + global_fn(x, 0) + variadic(x, 0) + variadic(r, 0);
    r += recursive_same(x, 0) + recursive_other(x, 0) + even(x, 1);
    r += middle(x, 0) + middle(r, 0) + guard(x, 1) + guard(r, 1);
    if (ret_const(x) == 7) { r += ext(1); }
    if (ret_const(r) != 7) { r += ext(2); }
    if (ret_nonnull(x) == 0) { r += ext(3); }
    if (ret_two(x) > 1) { r += ext(4); }
    if (ret_maybe(x) == 0) { r += ext(5); }
    if (ret_early(x) == 7) { r += ext(6); }
    r += below(x, -1) + below(r, -1) + below_unsigned(x, -1) + below_unsigned(r, -1);
    r += by_value((S8){ s, 5 }, x) + by_value((S8){ s + 1, 5 }, r) + two_ints((Two){ x, 9 }, x) + two_ints((Two){ r, 9 }, r);
    r += loops(x, 0) + loops(r, 0);
    return r;
}
int (*escape(void))(int, int) { return named; }
