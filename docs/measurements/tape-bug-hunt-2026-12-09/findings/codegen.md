# codegen: findings

Compiler: build/tapehunt/compiler-release. Every repro below was run by hand; "kept" means the object's .comment
has "buster tape" and BUSTER_TEST_TAPE_BAILS stayed empty. No related issue was found by
`gh api search/issues` for any of them (queries noted per entry).

## 1. CRASH: `int`/`long` read through a register, converted to float/double after a call or conditional (SIGSEGV)

Repro: findings/codegen/crash-int-memory-operand-float-call.c

```c
double sin(double);
double f(double d, int *n) { return *n * sin(d); }
```

```
$ ./compiler-release -c findings/codegen/crash-int-memory-operand-float-call.c -o /tmp/x.o
Segmentation fault                                  (exit 139; no -w, no other option needed)
$ ./compiler-release -c --no-tape findings/codegen/crash-int-memory-operand-float-call.c -o /tmp/x.o    -> exit 0, silent
$ clang -c ...                                                                                          -> exit 0, silent
```

gdb: `tape_object_reloc (sym=<huge>) <- tape_x_global <- tape_cc_convert_float (c_tape_values.c:2309) <-
tape_cc_convert_narrow <- tape_cc_convert <- tape_cc_binary_float (c_tape_values.c:2913) <- tape_cc_reduce`; the
left operand is `{kind = TAPE_VALUE_IND_SLOT (5), sym = 0xfffffff8}`.

Boundary (each line is a whole unit; all crash unless noted):
- The operand is a signed `int` or `long` object reached through a register: `*n`, `s->n`, `n[i]`, `a[i]` of a
  local array, or a global that is not static under the default (PIE) options, which the path reaches through the
  GOT: `int n; double f(double d) { return n * sin(d); }`. It is converted to float/double implicitly AFTER
  something that spills registers was evaluated:
  - a binary operator's right operand holding a call (`*n * sin(d)`, `a < id()`, `s->n * id()`, `a[i] - id()`,
    `d = a + id()`, `ga += n * sin(d)`, `a + (double)id_int()`, `a + (x + id_int())`, `n + 0.5 * id()`), or a
    conditional (`ga * (c ? g : g)`, `(*pa) * (c ? g : 2)`); a unary plus on the operand changes nothing;
  - a later argument of the same call: `void g(double, int); g(*p, id());`, `g(ga, id())`, `g(ga, c ? 1 : 2)`,
    `void g(float, int); g(s->n, id())`.
  - a complex product or quotient on the right, with no call in the source (the path calls `__muldc3`/`__divsc3`):
    `double _Complex f(long *p, double _Complex z) { return *p + z * z; }`
    (findings/codegen/crash-int-memory-operand-complex-libcall.c),
    `float _Complex f(int *p, float _Complex z) { return *p - (z / z); }`. Fine there: `*p - z`, `*p + (z + w)`
    (no call), `unsigned *p`, `short *p`, `double *p`, an `int p` parameter.
- Fine: `short`/`unsigned`/`unsigned long` operands (loaded into a register before the conversion), a
  home-register local or parameter (`int f(int a) { return a == id(); }`), an rbp local or `a[1]` of a local array, a
  `static` global, any global with `-fno-pic`/`-fno-pie`, the call on the left (`id() < a`), an explicit cast
  (`(double)a + id()`), an int right operand (`ga * (c || g)`), `n * 0.5 + id()` (converted before the call).

Suspected cause: at the call (or the conditional) the pending operand, a TAPE_VALUE_IND through a register, is
spilled and becomes TAPE_VALUE_IND_SLOT (c_tape_x86.c:1844). tape_cc_convert_float's integer-to-float branch
(c_tape_values.c:2273-2310) keeps a signed 32/64-bit operand in memory (`BUSTER_TAPE_KINDS_MEMORY` includes
IND_SLOT) and calls `tape_x_rm(cc, cvtsi2sd, x, v, 0)` without `tape_cc_ready(cc, v)` (which reloads an IND_SLOT;
the other consumers call it); tape_x_rm_other then treats the IND_SLOT as a GLOBAL whose `sym` is the frame offset
(-8) and indexes `compiled->syms` with it.
Searches: "tape IND_SLOT convert float", "tape segfault cvtsi2sd": nothing.

## 2. MISCOMPILE: a 64-bit value cast to (unsigned) __int128 and spilled before its use reads 8 bytes of garbage as its high half

Repro: findings/codegen/i128-widened-register-spilled.c (kept, no option needed)

```c
typedef unsigned __int128 u128;
static int id(int x) { return x; }
unsigned gm = 5; long gl = -7;
static u128 add(void) { return (u128)gm + id(3); }
static u128 shl(void) { return (u128)gm << id(3); }
static __int128 mul(void) { return (__int128)gl * id(3); }
static int cmp(void) { return (u128)gm < id(9); }
```

```
$ ./compiler-release -c F.c -o t.o && clang t.o -o t && ./t
add 00007fff6618f0000000000000000008
shl 0003fffb30c780000000000000000028
mul 00017ffe324ad002ffffffffffffffeb
cmp 0
sel 00000000000000000000000000000028
$ clang -O0 (same at -O2, same as --no-tape)
add 00000000000000000000000000000008
shl 00000000000000000000000000000028
mul ffffffffffffffffffffffffffffffeb
cmp 1
sel 00000000000000000000000000000028
```

The code for `add` (objdump): `mov (%rax),%eax; mov %rax,-0x8(%rbp); ...; call id; movslq %eax,%rax;
movdqu -0x8(%rbp),%xmm15; movdqu %xmm15,-0x20(%rbp)`: 8 bytes are spilled, 16 are read back; the high half is the
saved rbp here (in a larger frame it is the neighbouring temporary, so the result is often right by luck: the same
expression inside a long `main` printed the right value).

Boundary: the left operand must be a cast (or other conversion made before the right operand is evaluated) of a
value of at most 64 bits that is not a constant, and something between it and the operator must spill registers:
a call (`(u128)x + id(3)`, also with x a parameter, `q[1]`, a long: + - * / | << < all wrong), or a conditional or
`||` in the right operand (`(u128)gm + (vz ? 1 : 3)`, `(u128)gm + (vz || gm)`: wrong in the variant file's a4/a5;
in the repro's `sel` the frame happens to hold zeros), or a call in a LATER ARGUMENT of the same call:
`show((__int128)x, id(1))` and `va(2, (__int128)x, id(1))` print `fffffffffffffffbfffffffffffffffb 1` for x = -5
and `00000000000000050000000000000005 1` for 5 (the high half is the low half's neighbour); `show(x, id(1))`, whose
conversion to the parameter's type is made after the arguments, is right. Fine: a 128-bit object (`u128 w = gm; w + id(3)`), the call
on the left (`id(3) + (u128)gm`), a right operand that is a plain object or constant.

Suspected cause: tape_cc_convert_wide (c_tape_values.c:3736-3746) leaves a widened value as a TAPE_VALUE_REG of
128-bit type ("the value as 64 bits, which stand for their extension", sign in BUSTER_TAPE_VALUE_WIDE_SIGNED).
tape_cc_spill_value (c_tape_x86.c:1822-1852) stores that register in an 8-byte slot and makes the value a
TAPE_VALUE_LOCAL of the same 128-bit type, dropping `flags`; every 128-bit consumer (tape_cc_wide_write,
tape_cc_wide_to_memory, tape_cc_wide_half_load, c_tape_values.c:3689-3698, c_tape_i128.c:452) reads a memory operand of
that type as 16 bytes.
Searches: "tape 128-bit spill register widened": nothing.

## 3. MISCOMPILE: a signed bit-field (width <= 32) in an 8-byte storage unit, converted to unsigned int and widened, keeps its sign's copies in bits 32-63

Repro: findings/codegen/bitfield-signed-in-8-byte-unit-to-unsigned.c (kept, no option needed)

```c
struct B { unsigned long pre : 1; int m : 32; } b = { 1, -5 };
struct H { unsigned long pre : 33; int m : 20; } h = { 1, -5 };
volatile int one = 1;
    unsigned long r;
    r = (unsigned)b.m;        /* 1 */
    r = (unsigned)h.m;        /* 2 */
    r = b.m * 1u;             /* 3 */
    r = one ? b.m : 1u;       /* 4 */
    double d = (unsigned)b.m; /* 5 */
    ... &p[(unsigned)b.m] == a   /* 6: p = a - 4294967291UL */
```

```
tape:                       clang -O0 / -O2 / --no-tape:
1 fffffffffffffffb          1 fffffffb
2 fffffffffffffffb          2 fffffffb
3 fffffffffffffffb          3 fffffffb
4 fffffffffffffffb          4 fffffffb
5 -5.0                      5 4294967291.0
6 0                         6 1
```

Boundary: the field must be signed, at most 32 bits wide, and loaded by the 8-byte path (its unit is 8 bytes:
`unsigned long pre : 1; int m : 32;`, `unsigned long pre : 33; int m : 20;`); then the int value must become an
`unsigned int` without an instruction (a cast, the usual arithmetic conversions of `* 1u`, a conditional's other
arm being unsigned) and then be widened to 64 bits (assignment to unsigned long/long, a subscript, a conversion to
double, a 64-bit comparison). Fine: the same field in a 4-byte unit (`struct { int m : 32; }`,
`struct { unsigned pre : 1; int m : 17; }`, `unsigned long pre : 1; int m : 17` which the path reads as 4 bytes),
but NOT `struct { int m0 : 31; short m1 : 16; }` or `struct { int m0 : 31; int m1 : 16; }`: there m0's unit is 8
bytes and `g <= (unsigned)bs.m0` (g a long 256, m0 = -8) is 0 where clang gives 1,
`b.m + hu`, `b.m | hu`, `-b.m + 0u` (a 32-bit instruction clears the top), `r = b.m` (int to long: movslq).

Suspected cause: tape_cc_bitfield_load64 (c_tape_values.c:1978-2016) shifts the field down with a 64-bit `sar`
and returns `{ kind = REG, flags = 0, type = int }`; a register of 32-bit type with `flags == 0` is taken to be
clean, so the later unsigned-int-to-64-bit conversion (c_tape_values.c:2452-2461, "else if (v->flags != 0) mov
r32, r32") emits nothing. The 4-byte path (tape_cc_bitfield_load) shifts with 32-bit instructions, which clear
the top half.
Searches: "tape bit-field sign extension unsigned conversion": nothing.

## 4. MISCOMPILE: `__typeof__` of an rvalue keeps the operand's qualifiers, so `_Generic` picks another association

Repro: findings/codegen/typeof-rvalue-keeps-qualifiers.c (kept, no option needed)

```c
volatile float vf; volatile int vi; const int ci = 1;
    static __typeof__(+vf) a;        /* float */
    static __typeof__((0, vi)) b;    /* int */
    static __typeof__(vi++) c;       /* int */
    static __typeof__((volatile int)vi) d; /* int */
    static __typeof__((0, ci)) e;    /* int */
    printf("%d", _Generic(&a, volatile float *: 1, float *: 2));   ... likewise b, c, d; e with const int *
```

```
$ ./compiler-release -c F.c -o t.o && clang t.o -o t && ./t      -> 11111
$ --no-tape, clang -O0, clang -O2, gcc                            -> 22222
```

Boundary (36 shapes tried with a `static __typeof__(e) t_; _Generic(&t_, ...)` macro). The path keeps the
qualifier for: unary `+` and `-` of a volatile/const `float`, `double`, `long double`, `__int128` object (also a
member `+s.f`, `+ps->f`); a comma's right operand `(0, x)` of any qualified scalar (int, float, pointer, array
element); postfix `x++`/`x--` of a volatile int, long, float, pointer, `_Bool`, member, array element; a cast to a
qualified type `(volatile int)vi`; a statement expression `({ vi; })`. It drops it, as clang does, for unary `+`/`-`
of int, long, char, `_Bool`; `~`, `!`, binary operators, `++x`, `x = 1`, `x += 1`, `c ? x : x`, `(int)x`.
A second visible effect: `__typeof__((0, ci)) x; x = 2;` or `PI((+vf))`-style macros that pass `&t_` to a
`const void *` parameter make the path leave ("a pointer's conversion that drops its pointee's qualifiers",
"a const automatic object without an initializer") where the full pipeline is silent; that is only a lost unit.

Suspected cause: tape_cc_typeof_value (c_tape_typeof.c:148-161) returns `v->type` as it is ("not converted: ... a
qualified object's is qualified"), without asking whether the value is still an lvalue; the operators above leave
the operand's type handle (with BUSTER_TAPE_TYPE_CONST/VOLATILE) on a value that no longer names the object.
Searches: "typeof qualifiers volatile tape": #4622 (open; the typeof shapes the path still leaves) does not mention
qualifiers.

## 5. MISCOMPILE: a floating, long double or 128-bit value stored to a bit-field is converted to `int` first

Repro: findings/codegen/bitfield-store-of-float-or-int128-through-int.c (kept, no option needed)

```c
struct A { unsigned m : 32; } a;  struct D { long m : 40; } d;
struct E { unsigned long m : 33; } e;  struct G { unsigned long m : 64; } g;
volatile double v3e9 = 3e9, v1e18 = 1e18;  volatile __int128 w = 0x1234567890;
    a.m = v3e9;            /* 1 */      d.m = v3e9;   /* 2 */      e.m = 3e9;   /* 3: a constant */
    g.m = v1e18;           /* 4 */      d.m = w;      /* 5 */
    d.m = 1; d.m += v3e9;  /* 6 */      struct D l = { v3e9 };  /* 7 */
```

```
tape:                     clang -O0 / -O2 / -fsanitize=undefined / --no-tape:
1 80000000                1 b2d05e00
2 ffffffff80000000        2 b2d05e00
3 1b2d05e00               3 b2d05e00
4 ffffffff80000000        4 de0b6b3a7640000
5 34567890                5 1234567890
6 ffffffff80000000        6 b2d05e01
7 ffffffff80000000        7 b2d05e00
```

Boundary: the stored value's type is float, double, long double, `__int128` or `unsigned __int128` (anything not
in a general register class) and its value is outside `int`'s range; the field is of any declared type that can
hold more (`unsigned : 32`, `long : 40`, `unsigned long : 33`, `: 64`, `long long : 63`). Assignment, compound
assignment (`+=`, `-=`, `*=` with a floating right operand), an automatic record's initializer, and a constant
(`e.m = 3e9` folds to 0x1b2d05e00: the constant is narrowed to int, then sign-extended into 33 bits) all go wrong.
Fine: values inside int's range (`d.m = -1000.7`), an explicit cast (`d.m = (long)v3e9`), a 64-bit integer value.

Suspected cause: tape_cc_assign's bit-field branch (c_tape_values.c:2746-2757): "if (!tape_class_in(from,
BUSTER_TAPE_CLASSES_GP) || ...) tape_cc_convert(cc, value, from, boolean ? BUSTER_TAPE_T_BOOL :
BUSTER_TAPE_T_INT)": the conversion's target is int, not the field's declared type (`declared`, read two lines
above for the _Bool test only).
Searches: "tape bit-field float assignment conversion": nothing.

## 6. CONTRACT: `bitfield /= int128` and `bitfield %= int128` are kept, and the full pipeline fails on them (internal compiler error)

Repro: findings/codegen/full-pipeline-ice-bitfield-divide-by-int128.c

```c
struct B { int m : 9; } b;
__int128 w;
void f(void) { b.m %= w; }
void g(void) { b.m /= w; }
```

```
$ ./th.sh findings/codegen/full-pipeline-ice-bitfield-divide-by-int128.c
... kept=yes t=0 n=1 c=0 CONTRACT(no-tape-says)
$ ./compiler-release -c --no-tape findings/codegen/full-pipeline-ice-bitfield-divide-by-int128.c -o /dev/null
F.c:5:6: error: internal compiler error: the lowered function breaks a rule of Tier 0's (a binary operation's operands) at entry 14
1 error generated.            (exit 1; clang compiles it silently)
```

Boundary: `/=` and `%=` only (`+=` is fine), the left operand a bit-field of any declared type (`int : 9`,
`unsigned : 9`, `long : 40`), the right one `__int128` or `unsigned __int128`; `b.m = b.m % w` and `int b; b %= w`
are fine. The bug is the full pipeline's (its lowering), found because the tape path keeps the unit; the tape
path's own code for it stores the result through an int (finding 5).
Searches: `"breaks a rule of Tier 0" bit-field 128`: nothing.

## Covered with no difference found (kept units, tape output equal to clang -O0's, clang -O0 and -O2 agreeing)

Generators and probes are in build/tapehunt/codegen/ (`cg.py` is the shared model; `ck.sh` compares one file;
`kf2.py`/`kf3.py` drop the check lines that make the path leave). Counts are output lines compared.

- Binary/unary operators, casts and conditionals over every integer type (char to unsigned __int128, _Bool, enums,
  bit-fields), float, double and long double, operand forms (constants, home and frame locals, globals through the
  GOT and static, members, array elements, pointers, bit-fields, calls, parameters), folded and at run time, value,
  initializer and branch sinks: `gen1.py`, 234 files, 128,919 lines; with -fwrapv, -march=native -ffp-contract=off,
  -fPIC, -fno-pic, -g, -fomit-frame-pointer, -fstack-protector-all on samples.
- Assignment, compound assignment, ++/-- on every lvalue form, value used or not: `gen3.py`, g3 86 files 124,493
  lines and g3b (with the known findings' shapes avoided) 153 files 222,390 lines, no difference left in g3b.
- Argument, return, function-pointer and variadic conversions: `gen2.py`, g2b 105 files 164,674 lines (the rest
  were findings 1 and 2).
- Integer operators with a constant operand at the immediates' edges, both orders, compound and branch forms, over
  ~100 run-time values per type: `gend.py`, 6 files, 9,474 hash lines (each ~1,500 operations).
- Constant expressions as static initializers, enumerators, array bounds, case labels, bit-field initializers:
  `gen1s.py`, 40 files, 21,296 lines.
- Control flow (if/while/do/for/switch dense, sparse and at type edges, break/continue/goto with fuel) over char to
  unsigned long and enum conditions: `gen5.py`, 60 files, 55,772 lines; computed goto, Duff's device, goto into
  blocks, NaN in branch and value contexts (h1/).
- Register pressure: deep right-heavy trees full of calls, conditionals and `&&`/`||` over unsigned, int, long,
  __int128, double and long double; 8-argument and mixed callees: `gen6.py`, 120 + 12 files; frames with arrays
  up to 2 MiB, over-aligned locals, recursion; function bodies of 0.7 to 2.6 MiB, expressions of 4,000-9,000 terms,
  initializers of 6,000 elements, a 5,000-term `&&`/`||` chain (10 files, compared with clang -O0 only).
- Pointer arithmetic (every index type and form, pointee sizes 1 to 4096 bytes and arrays): `genp.py`, 30 files,
  27,367 lines.
- __int128 operators, shifts by every count class, comparisons, conversions: `gen8.py` (2,945 lines) besides
  gen1-3.
- __float128 (operators, comparisons, truths, conversions with every arithmetic type, ++/--, compound
  assignments, arguments in registers and on the stack, variadic, special values): `genq.py`, 24 files, 19,536 lines.
- float/double/long double _Complex (operators, conversions, compound assignments, arguments, results, members,
  infinities and NaNs through `__mul*c3`/`__div*c3`): `genc.py`, 24 files, ~43,000 lines (only finding 1's
  variant when a signed int/long is read through a pointer).
- GNU vectors of 16, 32 and 64 bytes (what the path takes: + - * on some lanes, & | ^ ~, comparisons, subscripts,
  casts, compound literals, arguments, results, operands spilled across calls): `gen9.py`, 9 files, ~57,000 lines;
  SSE/AVX intrinsics the path takes (h2/simd1.c, simd2.c).
- Builtins (clz/ctz/popcount, bswap, rotates, overflow builtins, classification and quiet comparisons, math,
  string and memory builtins): `genb.py`, 4 seeds; float literal rounding (`gen7.py`, 3,029 lines).
- Variable length arrays, cleanup variables, over-aligned locals in nested blocks and loops with
  break/continue/return and stack-argument calls: `genv.py`, 40 files; statement expressions, sizeof, _Generic,
  __typeof__, __auto_type, conditional type rules (h2/se1.c); home registers against setjmp, `register ... asm`,
  asm clobbers and shadowing (h3/).
- `#pragma STDC FENV_ACCESS ON` under the four rounding modes with exception flags (`genf.py`, 8 files),
  `clang fp eval_method(double|extended)`, `exceptions(strict)`, `float_control`, `FP_CONTRACT OFF` over gen1 and
  gen3 floating files (25 files).

Known and not re-reported: with FMA in the target (-mfma, -march=native) `a * b + c` is not contracted (#4451).

## Leads not finished

- g3/i21wv.c: the tape-built program crashed at run time after check 1288 in the first g3 batch (before the
  findings' shapes were avoided); not reduced, probably finding 2 or 5 corrupting a value used as an index.
- The crashes in g2b (f10, m22, m8 ...) and g3b (f15, f4) were reduced to lines that hold finding 1's shape
  (argument or operand variant); each line was not separated further.
- h3/cleanup2.c (cleanup variables of every type against return/break/continue/switch) still leaves ("a cleanup
  function whose parameter doesn't take the variable's address"); not reworked into a kept shape.
- `gend.py` seeds 7-24 were not run.
