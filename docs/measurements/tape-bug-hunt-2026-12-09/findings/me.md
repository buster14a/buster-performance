# Findings (coordinator)

## 1. CONTRACT: a second tag specifier after a tag or typedef name is accepted
`struct S { int a; } struct T { int b; } x;` — kept by tape; `--no-tape` and clang: "expected ';' after struct".
Also kept: `enum E { A } enum F { B } x;`, `struct S {..} enum E {..} x;`, `struct S {..} struct S x;`,
`struct S struct S x;` (after a definition), `union U {..} struct T {..} x;`, `typedef int T; T struct S {..} x;`,
`enum E struct S x;`, in a block, a member list, a typedef, a function's result type and a `sizeof` type name.
Refused correctly: a tag then a keyword (`struct S {..} int x;`, `double`, `unsigned`, `void *`), `int struct S {..} x;`.
Cause: `tape_cc_spec_type` (c_tape_types.c:2857) only tests `(bits & ~BUSTER_TAPE_SPEC_OTHER) != 0`, and the
record/enum specifier paths set `spec->bits |= BUSTER_TAPE_SPEC_OTHER` (c_tape_types.c:3343, and the `=` forms at
3036/3161) without `BUSTER_TAPE_SPEC_REPEAT(spec, (spec->bits & BUSTER_TAPE_SPEC_OTHER) != 0)`, which only
`__float128` (2965) does. Repro: findings/me/two-tag-specifiers.c; variants in me/v/.

## 2. INCONSISTENCY (link): fabs/fabsf/fabsl are library calls on the tape path
findings/me/libm-fabs-link.c: `fabs(d)`, `fabsf(f)`, `fabsl(l)` through <math.h>. clang -O0 and `--no-tape` inline them
(no undefined symbol); the tape object has `U fabs`, `U fabsf`, `U fabsl` (and `U copysign*`, `U abs`, `U labs`,
which libc.so has). `clang lm.t.o` without -lm fails with 3 undefined references; clang's and --no-tape's objects link.
(`__builtin_fabs` is documented as bound late; the library names are not.)

## 3. INCONSISTENCY (coverage): under -w the path still leaves for warnings nothing can print
`char f(void) { return 300; }` with `-w` leaves ("an integer constant an implicit conversion changes
(-Wconstant-conversion)"); so do -Wliteral-conversion, -Wformat, -Wtautological-constant-out-of-range-compare,
-Wpointer-bool-conversion, -Wnonnull, -Wdeprecated-declarations, -Wsizeof-pointer-memaccess, -Wsizeof-array-argument,
-Wconstant-logical-operand, -Wbitfield-constant-conversion, -Wincompatible-pointer-types, -Wimplicit-const-int-float-conversion,
the "truth clang knows" family and division by constant zero (me/wa2w.results). Other checks do honour -w
(tape.md names about a dozen). Of 150 csmith programs compiled with -w, 23 of the first 29 leaves were for
-Wconstant-conversion alone. Neither `-Wno-constant-conversion` nor `-Wno-everything` keeps the unit either.

## 4. CONTRACT: -Wimplicit-const-int-float-conversion is not checked at the usual arithmetic conversions
`int f(float x) { return x < 9223372036854775807; }` (and `x > 2147483647`, `d == 9007199254740993`,
`d + 18446744073709551615ull`) — kept by tape, `--no-tape` and clang warn. Every binary site is missing:
`== < >` either way round, `+ - * /`, `+=`/`*=`, a conditional's arm (`c ? x : 16777217`), an enumerator operand,
in `if`/`while` conditions. Checked (the unit leaves): initializers, arguments, returns, plain assignment;
correctly quiet: an exactly representable constant, an explicit cast, a long double operand, a const variable.
Cause: `tape_cc_conversion_check` (c_tape_values.c:622) has ten call sites (assignments, initializers, prototyped
arguments, returns, one builtin) and none where a binary operator or a conditional converts an integer constant
operand to the other operand's floating type. Probes: me/icf/ (18 of 24 are wrong accepts).
Realistic shape: range clamps such as `if (d >= LLONG_MAX)` / `f > INT_MAX`.

## 5. INCONSISTENCY (the two paths disagree; the full pipeline is wrong): _Generic of a const array
findings/me/generic-const-array-full-pipeline.c: `const char cs[] = "x"; _Generic((cs), char *: .., const char *: ..)`.
clang and the tape path select `const char *` (and `const int *` for a `const int[2]`); `--no-tape` selects
`char *` / `int *`: the full pipeline drops the element's qualifier in the array-to-pointer conversion of a
`_Generic` controlling expression. So a unit's behaviour changes with whichever path compiles it (the tape path
leaves this unit as soon as anything else in it makes it leave). Output: clang/tape `cchar* cint* cchar* cchar* char* cchar*`,
--no-tape `char* int* char* cchar* char* cchar*`.

## 6. SIDE (full pipeline, not tape): tier0 reads past `tier0_integer_depths[15]`
`compiler-asan -c -w codegen/g2/f33.c` (a unit the tape path leaves): `tier0.c:6446:33: runtime error: index 16 out of
bounds for type 'const uint8_t[15]'` — the conversion to F80 indexes the integer depths table with the stack depth
(`tier0_integer_depths[depth != 0 ? depth - 1 : 0]`) whatever the operand's class. UBSan/bounds build only; the
release build reads the bytes after the table.

## 7. CONTRACT: `printf("%n", p)` with `const int *p` is kept (clang and the full pipeline: -Wformat)
findings/me/format-n-const-pointee.c: `void f(const int *p) { printf("%n", p); }`. clang and `--no-tape`:
`warning: format specifies type 'int *' but the argument has type 'const int *' [-Wformat]`; the tape path keeps it
silently. Cause: `tape_cc_format_takes` (c_tape_expr.c:1031-1076) accepts a `%n` argument when
`pointee_basic == basic` and never looks at the pointee's `const`. The same for `%hn`, `%ln`, `%lln`, `%hhn`.

## Campaigns run by the coordinator, and their results

- csmith 2.3.0, clang -O0/-O2 and `--no-tape` as oracles (`csm-frozen.sh`, `fixcc.py`): 1,468 programs KEPT by the
  tape path (141 + 389 + 174 + 494 + 270 over five option sets), 0 run-time differences, 1 compiler crash
  (seed 40077 with `--float`, saved as `csm-c4/rc-40077.c`; the conversion crash of codegen.md finding 1). Most
  csmith programs leave the path, even under `-w` (finding 3), so csmith covers the path thinly.
- AddressSanitizer + UBSan build of the compiler over all 24,015 probe files written by the hunts: the reports were
  the conversion crash (codegen 1 / robust R15), finding 6, and the crashes robust.md lists; nothing else.
- Every `tests/**/*.c` of the repository (5,860 files) through `th.sh`: 4 units the tape path keeps and the full
  pipeline refuses, all 16-byte atomics (the full pipeline's limit, tape fixtures; not counted as findings).
- Inline assembly (7 kept shapes), `_Complex` arithmetic (results and NaN signs), `_Generic` typing (about 60
  cases), `setjmp`/`longjmp` with homes: no difference from clang.
