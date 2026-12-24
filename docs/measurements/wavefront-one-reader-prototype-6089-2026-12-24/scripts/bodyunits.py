#!/usr/bin/env python3
# bodyunits.py CC OPT [MAIN] [-O LEVEL]: one unit for each check of -O0's reader that no other list reaches, in a body
import sys,subprocess,re,os,multiprocessing as mp,collections
S='/tmp/claude-0/s/895168080754/scratchpad'; a=sys.argv[1:]; level='-O2'
if '-O' in a: i=a.index('-O'); level=a[i+1]; del a[i:i+2]
D=S+'/bu'; os.makedirs(D,exist_ok=True)
P='''typedef int V4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16))); typedef __int128 Q1 __attribute__((vector_size(16))); typedef long L8 __attribute__((vector_size(64))); typedef signed char B16 __attribute__((vector_size(16)));
struct S { int a, b; }; struct F { int n; int f[]; }; extern struct S s, *sp; extern int i, n, *p, arr[8]; extern double d; extern _Complex double z; extern __float128 f128; extern long double ld; extern V4 v; extern F4 fv; extern Q1 q1; extern L8 lv; extern B16 b16; extern __builtin_va_list ap; void g0(void); int g1(int); void cl(int*);
'''
B='''
oct_escape|const char* q = "\\777"; (void)q;
oct_escape_ok|const char* q = "\\377"; (void)q;
hex_escape|const char* q = "\\x1ff"; (void)q;
hex_escape_wide|const int* q = L"\\x1ffffffff"; (void)q;
hex_escape_u16|const unsigned short* q = u"\\x12345"; (void)q;
hex_none|const char* q = "\\xg"; (void)q;
ucn_bad|const char* q = "\\u12"; (void)q;
ucn_low|const char* q = "\\u0041"; (void)q;
adj_prefix|const void* q = L"a" u"b"; (void)q;
adj_prefix_ok|const void* q = "a" u"b"; (void)q;
adj_prefix_init|unsigned short q[] = u"a" U"b"; (void)q;
adj_prefix_sizeof|i = sizeof(L"a" u"b");
wide_init_char|char q[] = L"ab"; (void)q;
char_init_wide|int q[] = "ab"; (void)q;
char_empty|i = '';
char_long|i = 'abcde';
char_esc|i = '\\xfff';
imag|z = 3i;
imag_int|i = 3i;
imag_case|switch (i) { case 3i: i = 1; }
imag_bound|static int q[3i]; (void)q;
imag_f128|z = 3.0qi;
num_bad|i = 12abc;
num_bad2|d = 1.5xf;
num_oct|i = 089;
num_big|unsigned long q = 99999999999999999999999; (void)q;
num_hex|i = 0x;
num_exp|d = 1e;
num_hexf|d = 0x1.8;
vla_sizeof_case|int a[n]; switch (i) { case sizeof a: i = 1; }
vla_sizeof_type_case|switch (i) { case sizeof(int[n]): i = 1; }
vla_sizeof_static|static int q[sizeof(int[n])]; (void)q;
vla_sizeof_enum|enum { E = sizeof(int[n]) }; i = E;
vla_sizeof_bits|int a[n]; struct { int b : sizeof a; } t; (void)t;
vla_sizeof_assert|_Static_assert(sizeof(int[n]) > 0, "x");
vla_static|static int q[n]; (void)q;
vla_extern|extern int q[n];
vla_thread|static _Thread_local int q[n]; (void)q;
vla_member|struct { int a[n]; } t; (void)t;
vla_init|int q[n] = { 1 }; (void)q;
vla_init_empty|int q[n] = {}; q[0] = 1;
vla_lit|p = (int[n]){ 1 };
vla_lit_empty|p = (int[n]){};
vla_neg|int q[-1]; (void)q;
vla_ptr_static|static int (*q)[n]; (void)q;
vla_star|int q[*]; (void)q;
vla_goto|goto l; int q[n]; l: i = 1;
vla_switch|switch (i) { int q[n]; case 1: q[0] = 1; }
str_sub_case|switch (i) { case "abc"[1]: i = 1; }
str_sub_case_n|switch (i) { case "abc"[n]: i = 1; }
str_sub_case_out|switch (i) { case "abc"[9]: i = 1; }
str_sub_case_neg|switch (i) { case "abc"[-1]: i = 1; }
str_sub_str|switch (i) { case "abc"["\\1"[0]]: i = 1; }
str_sub_rev|switch (i) { case 1["abc"]: i = 1; }
case_dots|switch (i) { case 1 ... : i = 1; }
case_dots2|switch (i) { case 1 .. 3: i = 1; }
case_dots_rev|switch (i) { case 3 ... 1: i = 1; }
case_dots_dup|switch (i) { case 1 ... 5: i = 1; case 3: i = 2; }
case_dup|switch (i) { case 1: i = 1; case 1: i = 2; }
case_dup_conv|switch ((char)i) { case 1: i = 1; case 257: i = 2; }
case_float|switch (i) { case 1.5: i = 1; }
case_var|switch (i) { case n: i = 1; }
case_none|switch (i) { case : i = 1; }
case_out|case 1: i = 1;
case_semi|switch (i) { case 1; i = 1; }
case_call|switch (i) { case g1(1): i = 1; }
case_ptr|switch (i) { case (long)&i: i = 1; }
case_comma|switch (i) { case (1, 2): i = 1; }
default_dup|switch (i) { default: i = 1; default: i = 2; }
default_out|default: i = 1;
default_colon|switch (i) { default i = 1; }
switch_ptr|switch (p) { case 0: i = 1; }
switch_float|switch (d) { case 0: i = 1; }
switch_struct|switch (s) { case 0: i = 1; }
switch_noparen|switch i { case 0: i = 1; }
switch_empty|switch () { case 0: i = 1; }
enum_mix|enum { A = -1, B = 0xffffffffffffffffUL }; i = A;
enum_big|enum { A = 0xffffffffffffffffffUL }; i = A;
enum_big2|enum { A = (__int128)1 << 70 }; i = 1;
enum_over|enum { A = 0xffffffffffffffffUL, B }; i = 1;
enum_dup|enum { A, A }; i = A;
enum_empty|enum {} e; (void)e;
enum_nobody|enum Nowhere e; (void)e;
enum_nobody_fwd|enum Nowhere; i = 1;
enum_float|enum { A = 1.5 }; i = A;
enum_var|enum { A = n }; i = A;
enum_nocomma|enum { A B }; i = 1;
enum_redef|enum E { A }; enum E { B }; i = 1;
enum_tag_struct|enum S { A }; struct S t; i = 1;
struct_as_enum|struct E { int a; }; enum E t; i = 1;
struct_as_union|{ struct T { int a; }; union T t; (void)t; }
struct_redef|struct T { int a; }; struct T { int b; }; i = 1;
struct_inc|struct T t; (void)t;
struct_inc_ptr|struct T* t = 0; t->a = 1;
struct_inc_deref|struct T* t = 0; (void)*t;
struct_inc_size|struct T* t = 0; i = sizeof *t;
struct_inc_arr|struct T t[2]; (void)t;
struct_member_self|struct T { struct T t; }; i = 1;
struct_member_void|struct T { void t; }; i = 1;
struct_member_fn|struct T { int t(void); }; i = 1;
struct_member_dup|struct T { int a; int a; }; i = 1;
struct_member_dup_anon|struct T { int a; struct { int a; }; }; i = 1;
struct_member_flex|struct T { int a[]; int b; }; i = 1;
struct_member_static|struct T { static int a; }; i = 1;
struct_member_init|struct T { int a = 1; }; i = 1;
struct_member_none|struct T { int; }; i = 1;
struct_member_nosemi|struct T { int a }; i = 1;
struct_noclose|struct T { int a; ; i = 1;
struct_member_bad|struct T { nope a; }; i = 1;
struct_member_kw|struct T { return a; }; i = 1;
struct_bits_i128|struct T { __int128 a : 70; } t; t.a = 1;
struct_bits_i128u|struct T { __int128 : 70; int b; } t; t.b = 1;
struct_bits_big|struct T { int a : 40; }; i = 1;
struct_bits_neg|struct T { int a : -1; }; i = 1;
struct_bits_zero|struct T { int a : 0; }; i = 1;
struct_bits_float|struct T { float a : 3; }; i = 1;
struct_bits_ptr|struct T { int* a : 3; }; i = 1;
struct_bits_var|struct T { int a : n; }; i = 1;
struct_bits_none|struct T { int a : ; }; i = 1;
struct_bits_addr|struct T { int a : 3; } t; p = &t.a;
struct_bits_size|struct T { int a : 3; } t; i = sizeof t.a;
struct_bits_align|struct T { int a : 3; } t; i = _Alignof(t.a);
struct_bits_typeof|struct T { int a : 3; } t; __typeof__(t.a) q = 1; i = q;
struct_deep|struct A { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { int a; } x; } x; } x; } x; } x; } x; } x; } x; } x; } x; } x; } x; } x; } x; } x; } x; } x; } t; (void)t;
mode_float|typedef float T __attribute__((mode(QI))); T t = 1; i = t;
mode_bad|typedef int T __attribute__((mode(XX))); T t = 1; i = t;
mode_bad2|typedef int T __attribute__((mode(DF))); T t = 1; i = t;
mode_object|int t __attribute__((mode(QI))) = 1; i = t;
mode_static|static int t __attribute__((mode(QI))) = 1; i = t;
mode_none|typedef int T __attribute__((mode())); T t = 1; i = t;
attr_section|static int t __attribute__((section)) = 1; i = t;
attr_section_int|static int t __attribute__((section(3))) = 1; i = t;
attr_section_auto|int t __attribute__((section("x"))) = 1; i = t;
attr_visibility|extern int t __attribute__((visibility("nope"))); i = t;
attr_visibility_int|extern int t __attribute__((visibility(3))); i = t;
attr_ifunc|extern int t(void) __attribute__((ifunc)); i = t();
attr_alias|extern int t __attribute__((alias("i"))); i = t;
attr_alias_none|extern int t __attribute__((alias)); i = t;
attr_ctor|extern void t(void) __attribute__((constructor(-1))); t();
attr_ctor_var|extern void t(void) __attribute__((constructor(n))); t();
attr_aligned_neg|int t __attribute__((aligned(-1))) = 1; i = t;
attr_aligned_3|int t __attribute__((aligned(3))) = 1; i = t;
attr_aligned_var|int t __attribute__((aligned(n))) = 1; i = t;
attr_aligned_big|int t __attribute__((aligned(1073741824))) = 1; p = &t;
attr_aligned_str|int t __attribute__((aligned("x"))) = 1; i = t;
attr_vector_0|int t __attribute__((vector_size(0))); (void)t;
attr_vector_3|int t __attribute__((vector_size(3))); (void)t;
attr_vector_12|int t __attribute__((vector_size(12))); (void)t;
attr_vector_var|int t __attribute__((vector_size(n))); (void)t;
attr_vector_struct|struct S t __attribute__((vector_size(16))); (void)t;
attr_vector_ptr|int* t __attribute__((vector_size(16))); (void)t;
attr_unknown|int t __attribute__((nope)) = 1; i = t;
attr_open|int t __attribute__((aligned(8)) = 1; i = t;
attr_single|int t __attribute__(aligned(8)) = 1; i = t;
attr_num|int t __attribute__((3)) = 1; i = t;
attr_empty|int t __attribute__(()) = 1; i = t;
attr_tls|extern int t __attribute__((tls_model("nope"))); i = t;
attr_cleanup|int t __attribute__((cleanup(cl))) = 1; i = t;
attr_cleanup_none|int t __attribute__((cleanup(nope))) = 1; i = t;
attr_cleanup_var|int t __attribute__((cleanup(i))) = 1; i = t;
attr_cleanup_empty|int t __attribute__((cleanup())) = 1; i = t;
attr_cleanup_goto|int t __attribute__((cleanup(cl))) = 1; void* q = &&l; goto *q; l: i = t;
attr_cleanup_static|static int t __attribute__((cleanup(cl))) = 1; i = t;
attr_packed|int t __attribute__((packed)) = 1; i = t;
attr_common|static int t __attribute__((common)) = 1; i = t;
attr_weak_static|static int t __attribute__((weak)) = 1; i = t;
attr_weak_auto|int t __attribute__((weak)) = 1; i = t;
attr_fallthrough|__attribute__((fallthrough)); i = 1;
attr_stmt|__attribute__((nope)) i = 1;
attr_label|l: __attribute__((unused)); i = 1;
alignas_3|_Alignas(3) int t = 1; i = t;
alignas_neg|_Alignas(-8) int t = 1; i = t;
alignas_less|_Alignas(1) int t = 1; i = t;
alignas_var|_Alignas(n) int t = 1; i = t;
alignas_reg|register _Alignas(16) int t = 1; i = t;
alignas_typedef|typedef _Alignas(16) int T; T t = 1; i = t;
alignas_type|_Alignas(double) int t = 1; i = t;
alignas_none|_Alignas() int t = 1; i = t;
alignas_noparen|_Alignas 16 int t = 1; i = t;
alignas_32|_Alignas(32) int t = 1; p = &t;
dims9|int t[1][1][1][1][1][1][1][1][1]; (void)t;
dims_big|char t[2147483648]; (void)t;
dims_big2|char t[65536][65536]; (void)t;
dims_big3|char t[2147483647]; char u[100]; t[0] = u[0] = 1;
dims_big_static|static char t[2147483647]; static char u[2147483647]; t[0] = u[0] = 1;
dims_open|int t[]; (void)t;
dims_open2|int t[2][]; (void)t;
dims_open_init|int t[] = { 1, 2 }; i = t[1];
dims_open_scalar|int t[] = 1; (void)t;
dims_float|int t[2.5]; (void)t;
dims_ptr|int t[p]; (void)t;
dims_void|void t[2]; (void)t;
dims_fn|int t[2](void); (void)t;
dims_noclose|int t[2; i = 1;
dims_zero|int t[0]; (void)t;
fn_ret_fn|int t(void)(void); i = 1;
fn_ret_arr|int t(void)[2]; i = 1;
fn_comma|int t(int, ); i = 1;
fn_dots|int t(...); i = 1;
fn_dots_mid|int t(int, ..., int); i = 1;
fn_void_two|int t(void, int); i = 1;
fn_void_named|int t(void x); i = 1;
fn_dup|int t(int a, int a); i = 1;
fn_bad|int t(nope a); i = 1;
fn_init|int t(int a = 3); i = 1;
fn_static|static int t(int a); i = 1;
fn_auto|auto int t(int a); i = 1;
fn_body|int t(int a) { return a; } i = 1;
fn_typedef|typedef int T(int); T t; i = t(1);
fn_typedef_old|typedef int T(); T t; i = t(1);
fn_typedef_var|T t; typedef int T(int); i = 1;
fn_redecl|extern double g1(int); i = 1;
fn_redecl_var|extern int g1; i = 1;
fn_as_var|int g1; g1 = 2; i = g1;
auto_type_list|__auto_type t = { 1 }; i = 1;
auto_type_none|__auto_type t; i = 1;
auto_type_empty|__auto_type t = ; i = 1;
auto_type_two|__auto_type t = 1, u = 2; i = u;
auto_type_ptr|__auto_type *t = p; i = 1;
auto_type_void|__auto_type t = g0(); i = 1;
auto_type_static|static __auto_type t = 1; i = t;
auto_type_extern|extern __auto_type t; i = 1;
auto_type_bits|struct { int a : 3; } t; __auto_type u = t.a; i = u;
decl_dup|int t; int t; i = 1;
decl_dup_type|int t; double t; i = 1;
decl_dup_static|static int t; static int t; i = 1;
decl_dup_extern|extern int t; extern int t; i = t;
decl_dup_extern_type|extern int t; extern double t; i = 1;
decl_dup_typedef|typedef int T; typedef int T; T t = 1; i = t;
decl_dup_typedef_type|typedef int T; typedef double T; i = 1;
decl_void|void t; i = 1;
decl_noname|int; i = 1;
decl_noname_ptr|int *; i = 1;
decl_twice|int int t; i = 1;
decl_long3|long long long t; i = 1;
decl_mix|int double t; i = 1;
decl_unsigned_float|unsigned float t; i = 1;
decl_short_char|short char t; i = 1;
decl_two_storage|static extern int t; i = 1;
decl_typedef_init|typedef int T = 1; i = 1;
decl_extern_init|extern int t = 1; i = 1;
decl_static_var|static int t = n; i = t;
decl_static_call|static int t = g1(1); i = t;
decl_static_addr|static int* t = &i; i = *t;
decl_static_local|int u; static int* t = &u; i = *t;
decl_static_ref|static int t = 1; static int u = t; i = u;
decl_static_div|static int t = 1 / 0; i = t;
decl_static_struct|static struct S t = s; i = t.a;
decl_static_label|static void* t = &&l; l: i = 1; goto *t;
decl_static_label_diff|static int t = &&l - &&m; l: i = t; m: i = 2;
decl_static_label_none|static void* t = &&nowhere; goto *t;
decl_register_static|register static int t; i = 1;
decl_tls_auto|_Thread_local int t; i = 1;
decl_tls_static|static _Thread_local int t = 1; i = t;
decl_tls_var|static _Thread_local int t = n; i = t;
decl_const|const int t = 1; t = 2;
decl_restrict|int restrict t; i = 1;
decl_inline|inline int t; i = 1;
decl_noreturn|_Noreturn int t; i = 1;
decl_atomic_arr|_Atomic(int[2]) t; i = 1;
decl_atomic_fn|_Atomic(int(void)) t; i = 1;
decl_complex_int|_Complex int t; i = 1;
decl_complex_ptr|_Complex int* t; i = 1;
decl_int128|__int128 t = 1; i = t;
decl_after|int t = t2; int t2; i = 1;
decl_self|int t = t; i = t;
decl_nosemi|int t i = 1;
decl_comma|int t, ; i = 1;
decl_init_none|int t = ; i = 1;
decl_paren|int (t) = 1; i = t;
decl_paren_open|int (t = 1; i = 1;
init_scalar_two|int t = { 1, 2 }; i = t;
init_scalar_nest|int t = { { 1 } }; i = t;
init_scalar_empty|int t = {}; i = t;
init_many|int t[2] = { 1, 2, 3 }; i = t[0];
init_struct_many|struct S t = { 1, 2, 3 }; i = t.a;
init_struct_scalar|struct S t = 1; i = t.a;
init_struct_ptr|struct S t = sp; i = t.a;
init_desig_none|struct S t = { .c = 1 }; i = t.a;
init_desig_arr|int t[2] = { .a = 1 }; i = t[0];
init_desig_idx|struct S t = { [0] = 1 }; i = t.a;
init_desig_out|int t[2] = { [5] = 1 }; i = t[0];
init_desig_neg|int t[2] = { [-1] = 1 }; i = t[0];
init_desig_var|int t[2] = { [n] = 1 }; i = t[0];
init_desig_range|int t[8] = { [1 ... 3] = 1 }; i = t[2];
init_desig_range_rev|int t[8] = { [3 ... 1] = 1 }; i = t[2];
init_desig_range_out|int t[8] = { [6 ... 9] = 1 }; i = t[2];
init_desig_noeq|int t[8] = { [1] 1 }; i = t[1];
init_desig_noclose|int t[8] = { [1 = 1 }; i = t[1];
init_desig_old|struct S t = { a: 1 }; i = t.a;
init_desig_scalar|int t = { .a = 1 }; i = t;
init_desig_ranges|int t[2][2][2][2] = { [0 ... 1][0 ... 1][0 ... 1][0 ... 1] = 1 }; i = t[0][0][0][0];
init_str_long|char t[2] = "abcd"; i = t[0];
init_str_int|int t[2] = "ab"; i = t[0];
init_str_paren|char t[] = ("ab"); i = t[0];
init_str_brace|char t[] = { "ab" }; i = t[0];
init_str_brace2|char t[] = { "ab", 1 }; i = t[0];
init_arr_arr|int t[8] = arr; i = t[0];
init_arr_scalar|int t[8] = 1; i = t[0];
init_flex|struct F t = { 1, { 2, 3 } }; i = t.n;
init_flex_static|static struct F t = { 1, { 2, 3 } }; i = t.n;
init_ptr_float|int* t = 1.5; i = 1;
init_float_ptr|double t = p; i = 1;
init_int_struct|int t = s; i = t;
init_int_void|int t = g0(); i = t;
init_void_list|int t[2] = { g0() }; i = t[0];
init_vec_many|V4 t = { 1, 2, 3, 4, 5 }; v = t;
init_vec_scalar|V4 t = 1; v = t;
init_vec_desig|V4 t = { [1] = 2 }; v = t;
init_noclose|int t[2] = { 1, 2 ; i = 1;
init_dcomma|int t[2] = { 1,, 2 }; i = 1;
init_lcomma|int t[2] = { , 1 }; i = 1;
lit_inc|i = ((struct T){ 1 }).a;
lit_fn|(int(void)){ 1 };
lit_void|(void){ 1 };
lit_open|p = (int[]){ 1, 2 };
lit_vla|p = (int[n]){ 1, 2 };
lit_noclose|p = (int[]){ 1, 2 ;
lit_static|static int* t = (int[]){ 1, 2 }; i = *t;
elvis_struct|(void)(s ?: s);
elvis_void|(void)(g0() ?: g0());
elvis_mix|(void)(i ?: s);
elvis_ptr|p = p ?: arr;
elvis_none|i = i ?: ;
cond_none|i = i ? : 1;
cond_nocolon|i = i ? 1;
cond_struct|(void)(s ? 1 : 2);
cond_void_mix|i = i ? 1 : g0();
cond_struct_mix|s = i ? s : 1;
cond_structs|(void)(i ? s : *(struct F*)p);
cx_inc|(z + z)++;
cx_inc_ok|z++;
cx_mod|z = z % z;
cx_and|z = z & z;
cx_shift|z = z << 1;
cx_less|i = z < z;
cx_not|z = ~z;
cx_lnot|i = !z;
cx_f128|z = z * f128;
cx_ptr|z = z + p;
cx_ptr2|p = p + z;
cx_struct|z = z + s;
cx_idx|i = arr[(int)z];
cx_idx2|i = arr[z];
cx_real_ptr|i = __real__ p;
cx_real_struct|i = __real__ s;
cx_real_int|i = __real__ i;
cx_imag_lv|__imag__ z = 1;
cx_imag_int|__imag__ i = 1;
cx_builtin|z = __builtin_complex(1, 2);
cx_builtin2|z = __builtin_complex(1.0, 2.0f);
cx_builtin3|z = __builtin_complex(1.0);
vec_mul_i128|q1 = q1 * q1;
vec_div_i128|q1 = q1 / q1;
vec_mod_i128|q1 = q1 % q1;
vec_cmp_i128|q1 = (Q1)(q1 < q1);
vec_mod_float|fv = fv % fv;
vec_and_float|fv = fv & fv;
vec_not_float|fv = ~fv;
vec_shift_float|fv = fv << 1;
vec_mix|v = v + fv;
vec_mix_size|v = v + lv;
vec_scalar_float|v = v + 1.5;
vec_lnot|v = !v;
vec_land|i = v && v;
vec_cond|v = v ? v : v;
vec_cond_s|v = i ? v : v;
vec_idx|i = v[1];
vec_idx_out|i = v[9];
vec_idx_var|i = v[n];
vec_idx_ptr|i = v[p];
vec_addr|p = &v[1];
vec_cast|v = (V4)i;
vec_cast_size|v = (V4)lv;
vec_cast_f|v = (V4)fv;
vec_assign_f|v = fv;
vec_assign_s|v = 1;
vec_inc|v++;
vec_ptr|v = v + p;
vec_struct|v = v + s;
vec_shuffle|v = __builtin_shufflevector(v, v, 0, 1, 2, 9);
vec_shuffle_var|v = __builtin_shufflevector(v, v, 0, 1, 2, n);
vec_shuffle_s|v = __builtin_shufflevector(v, i, 0, 1, 2, 3);
vec_shuffle_n|v = __builtin_shufflevector(v, v);
vec_convert|fv = __builtin_convertvector(v, F4);
vec_convert_bad|fv = __builtin_convertvector(v, int);
asm_noparen|__asm__ "nop";
asm_notstr|__asm__(nop);
asm_notstr2|__asm__(3);
asm_unknown|__asm__("nope %0" : "=r"(i));
asm_out_rval|__asm__("" : "=r"(i + 1));
asm_out_noeq|__asm__("" : "r"(i));
asm_constraint|__asm__("" : "=Z"(i));
asm_clobber|__asm__("" : : : "nope");
asm_tied|__asm__("" : "=r"(i) : "5"(i));
asm_mem|__asm__("" : "=m"(i));
asm_struct|__asm__("" : : "r"(s));
asm_goto|__asm__ goto("" : : : : nowhere);
asm_named|__asm__("" : [x] "=r"(i) : "[y]"(i));
asm_colon|__asm__("" : : : : );
asm_open|__asm__("" : "=r"(i);
asm_float|__asm__("" : "=r"(d));
asm_x87|__asm__("fabs" : "=t"(ld) : "0"(ld));
goto_none|goto ;
goto_num|goto 3;
goto_undef|goto nowhere;
goto_int|goto *i;
goto_struct|goto *s;
goto_nostar|goto &&l; l: i = 1;
label_dup|l: i = 1; l: i = 2;
label_end|l: ;
label_decl|l: int t = 1; i = t;
label_addr_none|void* t = &&nowhere; goto *t;
label_local|__label__ l; goto l; l: i = 1;
label_local_none|__label__ l; goto l;
label_local_bad|__label__ 3; i = 1;
stmt_else|else i = 1;
stmt_else2|if (i) i = 1; i = 2; else i = 3;
stmt_do|do i = 1; while (i)
stmt_do_nowhile|do i = 1; i = 2;
stmt_do_noparen|do i = 1; while i;
stmt_while_decl|while (int t = 1) i = t;
stmt_while_void|while (g0()) i = 1;
stmt_for_two|for (i = 0; i < 1) i = 1;
stmt_for_four|for (i = 0; i < 1; i++; i++) i = 1;
stmt_for_decl|for (int t = 0; t < 1; t++) i = t;
stmt_for_static|for (static int t = 0; t < 1; t++) i = t;
stmt_for_typedef|for (typedef int T; i < 1; i++) i = 1;
stmt_for_struct|for (struct T { int a; } t = { 0 }; t.a < 1; t.a++) i = 1;
stmt_for_fn|for (int t(void); i < 1; i++) i = 1;
stmt_for_void|for (; g0();) i = 1;
stmt_for_out|for (int t = 0; t < 1; t++) i = 1; i = t;
stmt_if_noparen|if i i = 1;
stmt_if_empty|if () i = 1;
stmt_if_decl|if (i) int t = 1;
stmt_if_none|if (i)
stmt_brace|{ i = 1;
stmt_brace2|i = 1; }
stmt_paren|i = (1;
stmt_paren2|i = 1);
stmt_bracket|i = arr[1;
stmt_semi|i = 1
stmt_expr_none|i = ({ });
stmt_expr_decl|i = ({ int t = 1; });
stmt_expr_void|i = ({ g0(); });
stmt_expr_open|i = ({ 1; );
stmt_expr_struct|i = ({ s; }).a;
stmt_expr_break|for (;;) { i = ({ break; 1; }); }
stmt_expr_break_out|i = ({ break; 1; });
stmt_expr_return|i = ({ return; 1; });
stmt_expr_label|i = ({ l: 1; }); goto l;
stmt_typedef|typedef int T; T; i = 1;
stmt_type|int + 1;
stmt_return_void|return g0();
stmt_return_list|return { 1 };
stmt_kw|const; i = 1;
stmt_kw2|sizeof; i = 1;
stmt_kw3|case; i = 1;
stmt_static|static; i = 1;
stmt_assert|_Static_assert(0, "no");
stmt_assert_var|_Static_assert(n, "no");
stmt_assert_nomsg|_Static_assert(1);
stmt_assert_open|_Static_assert(1, "x"; i = 1;
stmt_assert_int|_Static_assert(1, 2);
stmt_assert_float|_Static_assert(1.5, "x");
va_arg_num|i = __builtin_va_arg(ap, 3);
va_arg_name|i = __builtin_va_arg(ap, i);
va_arg_none|i = __builtin_va_arg(ap);
va_arg_void|__builtin_va_arg(ap, void);
va_arg_inc|__builtin_va_arg(ap, struct T);
va_arg_arr|__builtin_va_arg(ap, int[2]);
va_arg_int|i = __builtin_va_arg(i, int);
va_arg_sizeof|i = sizeof(__builtin_va_arg(ap, 3));
va_arg_sizeof2|i = sizeof(__builtin_va_arg(ap));
va_start_fixed|__builtin_va_list q; __builtin_va_start(q, i);
va_copy_one|__builtin_va_list q; __builtin_va_copy(q);
offsetof_none|i = __builtin_offsetof(struct S);
offsetof_member|i = __builtin_offsetof(struct S, c);
offsetof_int|i = __builtin_offsetof(int, a);
offsetof_inc|i = __builtin_offsetof(struct T, a);
offsetof_idx|i = __builtin_offsetof(struct S, a[1]);
offsetof_num|i = __builtin_offsetof(struct S, 3);
offsetof_open|i = __builtin_offsetof(struct S, a;
offsetof_expr|i = __builtin_offsetof(s, a);
types_compat|i = __builtin_types_compatible_p(int, int);
types_compat_expr|i = __builtin_types_compatible_p(1, int);
types_compat_one|i = __builtin_types_compatible_p(int);
sizeof_builtin|i = sizeof(__builtin_nope(1));
sizeof_undecl|i = sizeof(nope);
sizeof_undecl_call|i = sizeof(nope(1));
sizeof_void|i = sizeof(void);
sizeof_fn|i = sizeof(g1);
sizeof_fn_t|i = sizeof(int(void));
sizeof_inc|i = sizeof(struct T);
sizeof_empty|i = sizeof();
sizeof_kw|i = sizeof return;
sizeof_many|i = sizeof(!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!i);
sizeof_minus|i = sizeof(-s);
sizeof_star|i = sizeof(*i);
sizeof_member|i = sizeof(s.c);
sizeof_arrow|i = sizeof(s->a);
sizeof_plus|i = sizeof(s + 1);
sizeof_call|i = sizeof(i(1));
sizeof_idx|i = sizeof(i[i]);
sizeof_inc_op|i = sizeof(++s);
sizeof_label|i = sizeof(&&nowhere);
alignof_none|i = _Alignof();
alignof_void|i = _Alignof(void);
alignof_inc|i = _Alignof(struct T);
alignof_expr|i = _Alignof(i + 1);
typeof_undecl|__typeof__(nope) t; i = 1;
typeof_bad|__typeof__(s + 1) t; i = 1;
typeof_void|__typeof__(g0()) t; i = 1;
typeof_empty|__typeof__() t; i = 1;
typeof_fn|__typeof__(g1) t; i = t(1);
generic_none|i = _Generic(i, double: 1);
generic_dup|i = _Generic(i, int: 1, int: 2);
generic_dup_def|i = _Generic(i, default: 1, default: 2);
generic_empty|i = _Generic(i);
generic_noctl|i = _Generic();
generic_bad|i = _Generic(i, int: s + 1, default: 2);
generic_other_bad|i = _Generic(i, int: 1, default: s + 1);
generic_other_undecl|i = _Generic(i, int: 1, default: nope);
generic_other_syntax|i = _Generic(i, int: 1, default: 1 +);
generic_inc|i = _Generic(i, struct T: 1, default: 2);
generic_vla|i = _Generic(i, int[n]: 1, default: 2);
generic_ctl_bad|i = _Generic(s + 1, default: 2);
generic_ctl_undecl|i = _Generic(nope, default: 2);
generic_colon|i = _Generic(i, int 1, default: 2);
generic_open|i = _Generic(i, int: 1;
generic_case|switch (i) { case _Generic(i, int: 1, double: 2): i = 1; }
choose|i = __builtin_choose_expr(1, 2, 3);
choose_bad|i = __builtin_choose_expr(n, 2, 3);
constp|i = __builtin_constant_p(i);
constp_bad|i = __builtin_constant_p(s + 1);
constp_undecl|i = __builtin_constant_p(nope);
call_few|i = g1();
call_many|i = g1(1, 2);
call_void|i = g1(g0());
call_struct|i = g1(s);
call_ptr_float|extern void t(int*); t(1.5);
call_float_ptr|extern void t(double); t(p);
call_open|i = g1(1;
call_dcomma|i = g1(1,,2);
call_comma|i = g1(1,);
call_int|i = i(1);
call_undecl|i = nope(1);
call_inc_ret|extern struct T t(void); t();
call_inc_arg|extern void t(struct T); t(s);
member_none|i = s.c;
member_int|i = i.a;
member_ptr|i = sp.a;
member_arrow|i = s->a;
member_num|i = s.3;
member_end|i = s.;
member_arr|i = arr.a;
member_fn|i = g1.a;
member_void|i = g0().a;
deref_int|i = *i;
deref_void|(void)*(void*)p;
deref_void_use|i = *(void*)p;
deref_struct|(void)*s;
deref_float|i = *d;
addr_rval|p = &(i + 1);
addr_reg|register int t = 1; p = &t;
addr_const|p = &3;
addr_call|p = &g1(1);
addr_cond|p = &(i ? i : n);
addr_comma|p = &(i, n);
addr_void|(void)&*(void*)p;
assign_rval|i + 1 = 2;
assign_const|3 = i;
assign_call|g1(1) = 2;
assign_arr|arr = p;
assign_fn|g1 = 0;
assign_struct|s = 1;
assign_struct2|i = s;
assign_cond|(i ? i : n) = 1;
assign_cast|(int)i = 1;
assign_void|i = g0();
assign_str|"abc" = 0;
assign_str_el|"abc"[0] = 1;
assign_const_obj|extern const int t; t = 1;
assign_const_ptr|extern const int* t; *t = 1;
assign_const_member|extern const struct S t; t.a = 1;
assign_op_struct|s += 1;
assign_op_ptr|p += p;
assign_op_float|d %= 2;
assign_op_ptrf|p += 1.5;
assign_none|i = ;
inc_rval|(i + 1)++;
inc_const|3++;
inc_struct|s++;
inc_arr|arr++;
inc_fn|g1++;
inc_void|++*(void**)p;
bin_none|i = 1 + ;
bin_two|i = 1 2;
bin_mod_float|i = d % 2;
bin_shift_float|i = d << 2;
bin_and_float|i = d & 2;
bin_ptr_add|i = p + p;
bin_ptr_mul|i = p * 2;
bin_ptr_and|i = p & 2;
bin_ptr_float|p = p + 1.5;
bin_ptr_sub|i = 1 - p;
bin_ptr_sub_ty|i = p - &d;
bin_ptr_cmp_f|i = p < 1.5;
bin_ptr_cmp_s|i = p == s;
bin_struct|i = s + 1;
bin_struct_cmp|i = s == s;
bin_void|i = 1 + g0();
bin_void_cmp|i = g0() == 1;
bin_land_struct|i = s && 1;
bin_land_void|i = g0() && 1;
bin_comma_void|i = (g0(), 1);
bin_comma_none|i = (1, );
un_minus_ptr|i = -p;
un_minus_struct|i = -s;
un_not_float|i = ~d;
un_not_ptr|i = ~p;
un_lnot_struct|i = !s;
un_plus_ptr|p = +p;
un_minus_void|i = -g0();
cast_struct|s = (struct S)1;
cast_from_struct|i = (int)s;
cast_arr|(void)(int[2])arr;
cast_fn|(void)(int(void))g1;
cast_ptr_float|p = (int*)1.5;
cast_float_ptr|d = (double)p;
cast_void_use|i = (void)1;
cast_bad|i = (nope)1;
cast_inc|(void)(struct T)s;
cast_open|i = (int 1;
cast_storage|i = (static int)1;
cast_name|i = (int x)1;
idx_int|i = i[1];
idx_float|i = arr[1.5];
idx_ptr|i = arr[p];
idx_struct|i = arr[s];
idx_void|i = ((void*)p)[1];
idx_inc|extern struct T* t; (void)t[1];
idx_none|i = arr[];
idx_fn|i = g1[1];
idx_commas|i = arr[1, 2];
kw_expr|i = int;
kw_expr2|i = struct S;
paren_empty|i = ();
paren_two|i = (1 2);
fname|const char* t = __func__; (void)t;
fname_assign|__func__ = 0;
fname_sizeof|i = sizeof __func__;
hash|# nope
stray|i = 1 @ 2;
stray2|i = `1`;
stray3|i = 1 \\ 2;
'''+r'''call7_extra|extern int g7(int, int, int, int, int, int, int, int); i = g7(1, 2, 3, 4, 5, 6, 7 8);
call7_few|extern int g7(int, int, int, int, int, int, int, int); i = g7(1, 2, 3, 4, 5, 6, 7);
call7_many|extern int g7(int, int, int, int, int, int, int); i = g7(1, 2, 3, 4, 5, 6, 7, 8);
call7_void|extern int g7(int, int, int, int, int, int, int); i = g7(1, 2, 3, 4, 5, 6, g0());
call7_struct|extern int g7(int, int, int, int, int, int, int); i = g7(1, 2, 3, 4, 5, 6, s);
call7_var|extern int gv(int, ...); i = gv(1, 2, 3, 4, 5, 6, 7, g0());
call_dbl_void|extern int gd(double, double); i = gd(1.0, g0());
call_dbl_extra|extern int gd(double, double); i = gd(1.0, 2.0 3.0);
call_struct_arg|extern int gs(struct S); i = gs(1);
call_struct_arg2|extern int gs(struct S); i = gs(sp);
call_struct_arg3|extern int gs(struct S); i = gs(*(struct F*)p);
call_agg_extra|extern int gs(struct S, int); i = gs(s, 1 2);
call_ptr_void|void (*q)(int) = 0; q(g0());
call_ptr_few|void (*q)(int) = 0; q();
call_ptr_many|void (*q)(int) = 0; q(1, 2);
call_ptr_extra|void (*q)(int) = 0; q(1 2);
call_ptr_struct|void (*q)(int) = 0; q(s);
call_vfn_use|i = g0();
call_vfn_arg|g1(g0());
call_vec|extern int gvv(V4); i = gvv(1);
call_vec2|extern int gvv(V4); i = gvv(fv);
call_vec3|extern int gvv(V4); i = gvv(lv);
call_cx|extern int gc(_Complex double); i = gc(p);
call_cx2|extern int gc(_Complex double); i = gc(s);
call_arr|extern int ga(int*); i = ga(s);
call_f128|extern int gq(__float128); i = gq(p);
call_i128|extern int gi(__int128); i = gi(s);
call_ld|extern int gl(long double); i = gl(p);
cx_spec_short|_Complex short t; i = 1;
cx_spec_i128|_Complex __int128 t; i = 1;
cx_spec_bool|_Complex _Bool t; i = 1;
cx_spec_alone|_Complex t = 1; i = 1;
cx_spec_void|_Complex void* t; i = 1;
const_deep|switch (i) { case ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((1)))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))): i = 1; }
const_deep_neg|switch (i) { case -(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(-(1)))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))): i = 1; }
const_generic|switch (i) { case _Generic(1, int: _Generic(1, int: _Generic(1, int: 2))): i = 1; }
const_generic_deep|switch (i) { case _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: _Generic(1, int: 2)))))))))))))))))))))))))))))))))))))))): i = 1; }
const_str_float|switch (i) { case 1.5["abc"]: i = 1; }
const_str_open|switch (i) { case "abc"[1: i = 1; }
const_str_name|switch (i) { case "abc"[nope]: i = 1; }
const_str_long|switch (i) { case "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"[1]: i = 1; }
const_undecl|switch (i) { case nope: i = 1; }
const_undecl_land|switch (i) { case 0 && nope: i = 1; }
const_undecl_enum|enum { A = nope }; i = 1;
const_undecl_dim|int t[nope]; i = 1;
const_undecl_static|static int t[nope]; i = 1;
const_undecl_bits|struct { int a : nope; } t; i = 1;
const_undecl_align|_Alignas(nope) int t; i = 1;
const_undecl_assert|_Static_assert(nope, "x"); i = 1;
const_num_assert|_Static_assert(12abc, "x"); i = 1;
const_num_case|switch (i) { case 12abc: i = 1; }
const_num_dim|int t[12abc]; i = 1;
const_num_enum|enum { A = 12abc }; i = 1;
const_div0|switch (i) { case 1 / 0: i = 1; }
const_mod0|static int t[1 % 0]; i = 1;
const_addr|switch (i) { case &i: i = 1; }
const_assign|switch (i) { case i = 1: i = 1; }
const_inc|switch (i) { case 1++: i = 1; }
const_cast_ptr|switch (i) { case (int*)1: i = 1; }
const_cast_struct|switch (i) { case (struct S)1: i = 1; }
const_float_cast|switch (i) { case (int)1.5: i = 1; }
const_float_add|switch (i) { case 1 + 1.5: i = 1; }
const_float_cmp|switch (i) { case 1.5 > 1: i = 1; }
const_stmtexpr|switch (i) { case ({ 1; }): i = 1; }
const_comma|enum { A = (1, 2) }; i = 1;
const_tern|switch (i) { case 1 ? 2 : n: i = 1; }
const_tern_bad|switch (i) { case 0 ? 2 : n: i = 1; }
const_elvis|switch (i) { case 1 ?: n: i = 1; }
const_nocolon|switch (i) { case 1 ? 2: i = 1; }
do_extra|do i = 1; while (i) i = 2;
do_body_void|do ; while (g0());
do_struct|do ; while (s);
while_struct|while (s) ;
while_extra|while (i i) ;
for_struct|for (; s;) ;
for_extra|for (i = 0; i < 3 4; i++) ;
for_nosemi|for (i = 0 i < 3; i++) ;
for_open|for (i = 0; i < 3; i++ i = 1;
if_struct|if (s) i = 1;
if_extra|if (i i) i = 1;
if_comma_none|if (i,) i = 1;
switch_extra|switch (i i) { case 1: i = 1; }
switch_void|switch (g0()) { case 1: i = 1; }
switch_vec|switch (v) { case 1: i = 1; }
switch_cx|switch (z) { case 1: i = 1; }
static_undecl|static int t = nope; i = 1;
static_undecl_addr|static int* t = &nope; i = 1;
static_undecl_list|static int t[] = { 1, nope }; i = 1;
static_undecl_member|static struct S t = { .a = nope }; i = 1;
static_undecl_fn|static int t = nope(1); i = 1;
static_member|static int t = s.a; i = 1;
static_member_addr|static int* t = &s.b; i = 1;
static_member_none|static int* t = &s.c; i = 1;
static_arrow|static int* t = &sp->b; i = 1;
static_idx|static int* t = &arr[2]; i = 1;
static_idx_var|static int* t = &arr[n]; i = 1;
static_deref|static int t = *p; i = 1;
static_struct_scalar|static struct S t = 1; i = 1;
static_ptr_float|static int* t = 1.5; i = 1;
static_float_ptr|static double t = &i; i = 1;
static_char_ptr|static char t = &i; i = 1;
static_vec|static V4 t = { 1, 2, 3, 4 }; v = t;
static_vec_many|static V4 t = { 1, 2, 3, 4, 5 }; v = t;
static_vec_cast|static V4 t = (V4)1; v = t;
static_vec_scalar|static V4 t = 1; v = t;
static_cx|static _Complex double t = 1.0 + 2.0; z = t;
static_cx_f128|static _Complex double t = 1.0 * 1.0Q; z = t;
static_lit|static struct S t = (struct S){ 1, 2 }; i = t.a;
static_lit_ptr|static struct S* t = &(struct S){ 1, 2 }; i = t->a;
static_cond|static int t = i ? 1 : 2; i = t;
static_str|static char t[2] = "abc"; i = t[0];
static_str_ptr|static char* t = "abc" + 1; i = t[0];
static_str_none|static char* t = "abc" 1; i = t[0];
static_noclose|static int t[2] = { 1, 2 ; i = 1;
static_sizeof|static int t = sizeof(nope); i = t;
static_extra|static int t = 1 2; i = t;
static_two|static int t = 1, u = nope; i = t;
init_two_nocomma|int t = { 1 2 }; i = t;
init_excess_nocomma|int t = { 1, 2 3 }; i = t;
init_arr_nocomma|int t[2] = { 1 2 }; i = t[0];
init_struct_nocomma|struct S t = { 1 2 }; i = t.a;
init_undecl|int t[2] = { nope }; i = t[0];
init_open_undecl|int t[] = { [nope] = 1 }; i = t[0];
init_open_var|int t[] = { [n] = 1 }; i = t[0];
init_open_range|int t[] = { [1 ... n] = 1 }; i = t[0];
init_open_neg|int t[] = { [-1] = 1 }; i = t[0];
init_open_dot|int t[] = { .a = 1 }; i = t[0];
init_open_range_rev|int t[] = { [3 ... 1] = 1 }; i = t[0];
init_nested_none|struct { struct S q; } t = { .q.c = 1 }; i = t.q.a;
init_nested_idx|struct { int q[2]; } t = { .q[3] = 1 }; i = t.q[0];
init_nested_scalar|struct S t = { .a.b = 1 }; i = t.a;
init_nested_scalar_idx|struct S t = { .a[0] = 1 }; i = t.a;
init_nested_many|struct { struct S q; int r; } t = { { 1, 2, 3 }, 4 }; i = t.r;
init_union_two|union { int a; float b; } t = { 1, 2 }; i = t.a;
init_union_desig|union { int a; float b; } t = { .c = 1 }; i = t.a;
init_desig_kw|struct S t = { .int = 1 }; i = t.a;
init_desig_num|struct S t = { .3 = 1 }; i = t.a;
init_desig_dots|struct S t = { ..a = 1 }; i = t.a;
init_desig_4ranges|int t[2][2][2][2][2] = { [0 ... 1][0 ... 1][0 ... 1][0 ... 1][0 ... 1] = 1 }; i = t[0][0][0][0][0];
init_bits_big|struct { int a : 3; } t = { 100 }; i = t.a;
init_ptr_int|int* t = 5; i = 1;
init_ptr_struct|int* t = s; i = 1;
init_fnptr|int (*t)(int) = g1; i = t(1);
init_fnptr_bad|int (*t)(int) = 1.5; i = 1;
init_enum|enum { A } t = 1.5; i = t;
init_bool_struct|_Bool t = s; i = t;
init_f128_ptr|__float128 t = p; i = 1;
init_i128_struct|__int128 t = s; i = 1;
init_ld_ptr|long double t = p; i = 1;
init_cx_ptr|_Complex double t = p; i = 1;
init_cx_struct|_Complex double t = s; i = 1;
init_atomic_struct|_Atomic int t = s; i = 1;
init_lit_undecl|i = (struct S){ nope }.a;
init_lit_many|i = (int){ 1, 2 };
init_lit_nested|i = ((struct S[2]){ { 1, 2 }, { 3, 4, 5 } })[0].a;
offsetof_extra|i = __builtin_offsetof(struct S, a b);
offsetof_dot|i = __builtin_offsetof(struct S, a.);
offsetof_first_idx|i = __builtin_offsetof(struct S, [1]);
offsetof_undecl|i = __builtin_offsetof(struct F, f[nope]);
offsetof_var|i = __builtin_offsetof(struct F, f[n]);
offsetof_void|i = __builtin_offsetof(struct F, f[g0()]);
offsetof_float|i = __builtin_offsetof(struct F, f[1.5]);
offsetof_ptr|i = __builtin_offsetof(struct F, f[p]);
offsetof_nocomma|i = __builtin_offsetof(struct S a);
offsetof_bits|struct T { int a : 3; }; i = __builtin_offsetof(struct T, a);
offsetof_case|switch (i) { case __builtin_offsetof(struct S, b): i = 1; }
offsetof_case_bad|switch (i) { case __builtin_offsetof(struct S, c): i = 1; }
uneval_hex|i = sizeof(L"\\xfffffffff");
uneval_oct|i = sizeof("\\777");
uneval_deep|i = sizeof(((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((i)))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))));
uneval_tern|i = sizeof(i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : i ? 1 : 2);
uneval_addr|i = sizeof(&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*&*p);
uneval_cast|i = sizeof((char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)(char)i);
uneval_neg|i = sizeof(-------------------------------------------------------------------------------i);
uneval_not|i = sizeof(~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~i);
uneval_real|i = sizeof(__real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ __real__ z);
uneval_inc|i = sizeof(i++ ++);
uneval_call|i = sizeof(g1(1)(2));
uneval_call_few|i = sizeof(g1());
uneval_nest|i = sizeof(sizeof(nope));
uneval_undecl_member|i = sizeof(nope.a);
uneval_extra|i = sizeof(i i);
uneval_op|i = sizeof(i + );
uneval_stmtexpr|i = sizeof(({ nope; }));
uneval_stmtexpr_ok|i = sizeof(({ int t = 1; t; }));
uneval_lit|i = sizeof((struct S){ 1, 2, 3 });
uneval_lit_undecl|i = sizeof((struct S){ nope });
uneval_generic|i = sizeof(_Generic(i, double: 1));
uneval_builtin|i = sizeof(__builtin_expect(nope, 1));
uneval_vfn|i = sizeof(g0());
uneval_arrow|i = sizeof(s->a);
uneval_mix|i = sizeof(i ? s : 1);
uneval_ptrs|i = sizeof(p + p);
uneval_shift|i = sizeof(d << 1);
uneval_typeof|__typeof__(p + p) t; i = 1;
uneval_typeof_kw|__typeof__ i t; i = 1;
uneval_typeof_open|__typeof__(i t; i = 1;
uneval_typeof_extra|__typeof__(i i) t; i = 1;
uneval_generic_ctl|i = _Generic(p + p, default: 1);
uneval_auto|__auto_type t = p + p; i = 1;
vm_two|int m = 3; int t[n][m]; t[0][0] = 1; i = t[0][0];
vm_ptr|int (*t)[n] = (int (*)[n])p; i = t[1][0];
vm_ptr_inc|int (*t)[n] = (int (*)[n])p; t++; i = t[0][0];
vm_ptr_atomic|_Atomic(int (*)[n]) t = 0; t++;
vm_typedef|typedef int T[n]; T t; t[0] = 1; i = t[0];
vm_typedef_sizeof|typedef int T[n]; i = sizeof(T);
vm_param|extern void t(int k, int a[k]); t(1, p);
vm_cast|i = ((int (*)[n])p)[1][0];
vm_case|switch (i) { case sizeof(int (*)[n]): i = 1; }
vm_typeof_effect|int (*t)[n] = 0; __typeof__(t[i++]) u; (void)u;
vm_float|int t[d]; (void)t;
vm_ptr_size|int t[p]; (void)t;
vm_struct_size|int t[s]; (void)t;
vm_void_size|int t[g0()]; (void)t;
vm_undecl|int t[n + nope]; (void)t;
vm_extra|int t[n n]; (void)t;
vm_ret|int t[n]; t[0] = 1; i = t[0]; return;
vm_loop|for (int k = 0; k < 3; k++) { int t[n]; t[0] = k; i = t[0]; }
vm_static_ptr|static int (*t)[n]; i = 1;
vm_goto_into|if (i) goto l; { int t[n]; t[0] = 1; l: i = 2; }
vm_switch_into|switch (i) { case 0: ; int t[n]; t[0] = 1; case 1: i = 1; }
attr_no_type|__attribute__((unused)) t = 1; i = 1;
attr_no_type2|__attribute__((aligned(8))) t; i = 1;
attr_not_supported|int t __attribute__((ms_struct)); i = 1;
attr_vec_float|float t __attribute__((vector_size(16))); (void)t;
attr_two|int t __attribute__((unused)) __attribute__((aligned(16))) = 1; i = t;
attr_comma|int t __attribute__((unused,)) = 1; i = t;
attr_nocomma|int t __attribute__((unused aligned(8))) = 1; i = t;
ext_alone|__extension__; i = 1;
ext_decl|__extension__ int t = 1 2; i = t;
ext_expr|__extension__ i = 1 2;
ext_twice|__extension__ __extension__ i = 1;
assert_extra|_Static_assert(1, "x") 3; i = 1;
assert_nosemi|_Static_assert(1, "x") i = 1;
type_struct_num|i = sizeof(struct 3);
type_enum_none|i = sizeof(enum);
type_struct_none|i = ((struct)i);
type_struct_kw|struct int t; i = 1;
type_atomic_none|_Atomic() t; i = 1;
type_atomic_open|_Atomic(int t; i = 1;
type_atomic_expr|_Atomic(i) t; i = 1;
type_ptr_num|i = (int*3)p;
type_fnptr|i = ((int (*)(int))g1)(1);
type_fnptr_bad|i = ((int (*)(nope))g1)(1);
type_arr_undecl|i = sizeof(int[nope]);
type_arr_open|i = sizeof(int[2);
type_arr_neg|i = sizeof(int[-1]);
type_two_names|i = sizeof(int a b);
type_const_only|const t = 1; i = 1;
type_volatile_ptr|int* volatile* const restrict t = 0; i = 1;
type_td_and_int|typedef int T; T int t; i = 1;
type_td_undecl|T t; i = 1;
type_td_shadow|typedef int T; { int T = 1; T t; } i = 1;
type_td_shadow2|typedef int T; { int T = 1; i = T; }
bi_complex_ptr|z = __builtin_complex(p, 1.0);
bi_complex_int|z = __builtin_complex(1, 2);
bi_complex_f128|__auto_type t = __builtin_complex(f128, f128); (void)t;
bi_name_value|i = (int)(long)&__builtin_expect;
bi_undef|__builtin_nope(1);
bi_undef_value|i = __builtin_nope;
bi_memcpy|__builtin_memcpy(p, arr, 4);
bi_memcpy_few|__builtin_memcpy(p);
bi_trap_arg|__builtin_trap(1);
bi_unreach_arg|__builtin_unreachable(nope);
bi_inf_arg|d = __builtin_inf(nope);
bi_fence_none|__atomic_thread_fence();
bi_fence_var|__atomic_thread_fence(n);
bi_atomic_struct|__atomic_store_n(&s, s, 5);
bi_atomic_float|__atomic_fetch_add(&d, 1.0, 5);
bi_atomic_int|__atomic_fetch_add(i, 1, 5);
bi_atomic_void|__atomic_load_n((void*)p, 5);
bi_atomic_inc|extern struct T* t; __atomic_load_n(t, 5);
bi_atomic_arr|i = __atomic_load_n(arr, 5);
bi_atomic_const|extern const int t; __atomic_store_n(&t, 1, 5);
asm_x87_int|__asm__("fabs" : "=t"(i) : "0"(i));
asm_x87_round|__asm__("frndint" : "=t"(ld) : "0"(ld));
asm_two_str|__asm__("" "" : "=r"(i));
asm_undecl|__asm__("" : "=r"(nope));
asm_undecl_in|__asm__("" : : "r"(nope));
asm_in_void|__asm__("" : : "r"(g0()));
asm_nocomma|__asm__("" : "=r"(i) "=r"(n));
asm_noparen_op|__asm__("" : "=r" i);
asm_vol|__asm__ __volatile__("" ::: "memory");
asm_vol_twice|__asm__ volatile volatile("");
asm_extra|__asm__("") i = 1;
asm_num|__asm__("" : "=r"(3));
asm_reg_var|register int t __asm__("ebx") = 1; __asm__("" : "+r"(t)); i = t;
asm_reg_bad|register int t __asm__("nope") = 1; i = t;
asm_label|int t __asm__("ebx") = 1; i = t;
br_dangling|if (i) else i = 1;
br_label_only|if (i) l: ; else i = 1; goto l;
br_continue_switch|for (;;) { switch (i) { case 1: continue; default: break; } break; }
br_break_if|for (;;) { if (i) break; else continue; }
br_break_nested|{ { break; } }
br_continue_if|if (i) continue;
br_break_label|l: break;
br_break_else|if (i) i = 1; else break;
br_break_do|do i = 1; while (0); break;
br_break_sw_after|switch (i) { case 1: break; } break;
br_break_value|for (;;) break 1;
br_continue_nosemi|for (;;) continue
ret_twice|return return;
ret_label|return l; l: i = 1;
sem_only|;;;
sem_expr_kw|i = if;
sem_expr_else|i = 1 else;
sem_comma_start|, i = 1;
sem_colon|i : 1;
sem_question|i ? ;
sem_rbracket|i] = 1;
sem_dot_start|.a = 1;
sem_assign_start|= 1;
sem_star_only|*;
sem_amp_only|&;
sem_plus_only|+;
sem_str_only|"abc";
sem_num_only|3;
sem_arrow_num|sp->3 = 1;
sem_dot_kw|s.int = 1;
sem_hash|i = # 3;
sem_ellipsis|i = ...;
nested_fn|int inner(int a) { return a; }
nested_fn_static|static int inner(int a) { return a; }
nested_kr|int inner(a) int a; { return a; }
kr_decl|int inner(a, b); i = 1;
kr_decl_ty|int inner(nope); i = 1;
self_call|tst(1);
self_addr|i = (int)(long)&tst;
self_assign|tst = 0;
self_shadow|int tst = 1; i = tst;
par_shadow|int k = 1; i = k;
par_assign_void|k = g0();
par_const|{ const int k = 1; k = 2; }
'''
def full(n,b): return P+(f'void tst(int k, ...) {{ {b}\n}}\n' if not n.startswith('stmt_return') else f'int tst(int k) {{ {b}\n}}\n')
def units():
    for l in B.strip().split('\n'):
        n,b=l.split('|',1); yield n,b
def run(d,p,o):
    r=subprocess.run(d+['-w','-c',p,'-o',o],capture_output=True,text=True,errors='replace'); return r.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',r.stderr.split('\n')[0])[:130]
def work(x):
    n,b=x; p=f'{D}/{n}.c'; open(p,'w').write(full(n,b)); cc,opt=a[0],a[1]; A=run([cc],p,p+'.a'); O=run([opt,level],p,p+'.b'); M=run([a[2],level],p,p+'.m') if len(a)>2 else (-1,'')
    c=subprocess.run(['clang','-w','-fsyntax-only',p],capture_output=True,text=True); return n,b,A,O,M,c.returncode
if __name__=='__main__':
    names=[u[0] for u in units()]; assert len(set(names))==len(names),[k for k,v in collections.Counter(names).items() if v>1]
    with mp.Pool(4) as pool: res=pool.map(work,units(),chunksize=8)
    print(len(res),'units; clang refuses',sum(r[5]!=0 for r in res),', cc',sum(r[2][0]!=0 for r in res),', opt',sum(r[3][0]!=0 for r in res))
    for n,b,A,O,M,c in res:
        if A[0] not in(0,1) or O[0] not in(0,1): k='CRASH'
        elif A[0] and not O[0]: k='LOST'
        elif O[0] and not A[0]: k='only opt'
        elif A!=O: k='message'
        else: continue
        print(f'{k:9}{n:24} clang {"refuses" if c else "accepts"} | cc {A[1][:80] if A[0] in(0,1) else A} | opt {O[1][:80] if O[0] in(0,1) else O} | main {"same as opt" if M==O else "same as cc" if M==A else M} | {b[:90]}')
