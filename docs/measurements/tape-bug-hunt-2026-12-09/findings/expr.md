# Tape hunt, area `expr`: contract wrong-accepts in expressions and statements

Compiler: `build/tapehunt/compiler-release`; oracle: clang 23.1.8 (`clang -c`, default warnings). A unit counts as
kept when `BUSTER_TEST_TAPE_BAILS=FILE compiler-release -c x.c -o x.o` exits 0, prints nothing, leaves FILE empty and
`readelf -p .comment x.o` has "buster tape". Every entry below was rerun by the script that wrote this file
(`build/tapehunt/expr/assemble.py`); the command blocks are its literal output, with the diagnostics' lines only.

About 22,500 single-violation probes ran (batches in `build/tapehunt/expr/*.txt`, rows in `*.results`; verdict script
`ex.sh`), plus about 600 by hand for the boundaries. 50 findings, error-level ones first.

## 1. [CONTRACT (error-level wrong-accept)] The result of prefix `++`/`--` is taken as an lvalue: `++a = 5`, `&++*q`, `(++x)++`, `--x += 1` compile

Repro `build/tapehunt/findings/expr/lvalue-increment-result.c`:

```c
int g(int a)
{
    ++a = 5;
    return a;
}
int *h(int *q)
{
    return &++*q;
}
void k(int x)
{
    (++x)++;
    --x += 1;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c lvalue-increment-result.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c lvalue-increment-result.c -o n.o; echo rc=$?
lvalue-increment-result.c:3:9: error: expression is not assignable
lvalue-increment-result.c:8:12: error: cannot take the address of an rvalue of type 'int'
lvalue-increment-result.c:12:10: error: expression is not assignable
lvalue-increment-result.c:13:9: error: expression is not assignable
rc=1
$ clang -c lvalue-increment-result.c -o c.o; echo rc=$?
lvalue-increment-result.c:3:9: error: expression is not assignable
lvalue-increment-result.c:8:12: error: cannot take the address of an rvalue of type 'int'
lvalue-increment-result.c:12:10: error: expression is not assignable
lvalue-increment-result.c:13:9: error: expression is not assignable
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `++x = 1`, `--x = 1`, `++x += 1`, `++(++x)`, `++++x`, `(++x)++`, `(++x)--`, `&++x`, `&--x`, `&++*q`, `&++q[1]`, `&++q->a`,
`++q->a = 1` on a bit-field, on `char`, `float`, pointer and global operands, in a `for` increment (`for (;; ++x = 1)`),
inside `__typeof__(++x = 1)`. Leaves correctly: postfix forms (`x++ = 1`, `x++++`, `++x++`, `&x++`), `-x = 1`, `(x + 1) = 1`,
`(int)x = 1`, `g() = 1`, `&++r` of a `register` variable, `sizeof(++x = 1)` (leaves for -Wunevaluated-expression).

Related: No issue found (searched `tape not assignable`, `tape lvalue`). #3820 is the const-object check next to it.

Suspected cause: `tape_cc_const_place_check` (c_tape_expr.c:490-498) and unary `&` (c_tape_expr.c:5418-5425) refuse only a place flagged
`BUSTER_TAPE_VALUE_TEMPORARY`; the value a prefix `++`/`--` leaves on the stack is still the operand's place without that flag.

## 2. [CONTRACT (error-level wrong-accept)] The result of an assignment or compound assignment is taken as an lvalue: `(a = b) = 7`, `&(*q += 1)`, `(x = y)++`

Repro `build/tapehunt/findings/expr/lvalue-assignment.c`:

```c
int f(int a, int b)
{
    (a = b) = 7;
    return a;
}
int *g(int *q)
{
    return &(*q += 1);
}
void h(int x, int y)
{
    (x = y)++;
    ++(x -= y);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c lvalue-assignment.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c lvalue-assignment.c -o n.o; echo rc=$?
lvalue-assignment.c:3:13: error: expression is not assignable
lvalue-assignment.c:8:12: error: cannot take the address of an rvalue of type 'int'
lvalue-assignment.c:12:12: error: expression is not assignable
lvalue-assignment.c:13:5: error: expression is not assignable
rc=1
$ clang -c lvalue-assignment.c -o c.o; echo rc=$?
lvalue-assignment.c:3:13: error: expression is not assignable
lvalue-assignment.c:8:12: error: cannot take the address of an rvalue of type 'int'
lvalue-assignment.c:12:12: error: expression is not assignable
lvalue-assignment.c:13:5: error: expression is not assignable
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `(x = y) = 1` (also as a `return` operand, through `*p`, `long = int`, a `const` right side), `(x += y) = 1`, `(x -= y) = 1`,
`(x <<= y) = 1`, `(x = y) += 1`, `(x = y)++`, `(x = y)--`, `++(x = y)`, `&(x = y)`, `&(x = y + 1)`, `&(x += 1)`, `&(*q += 1)`.
Leaves correctly: a constant right side (`&(x = 1)`, `(x = 1) = 0` on `_Bool`), a comma (`(x = y, y) = 1`, `(y, x = y) = 1`),
a conditional (`(y ? x : y) = 1`), a record assignment's member (`(s = t).a = 1`), a call's member (`g().a = 1`).
The linked program shows the C++ meaning: `(a = b) = 7; return a;` returns 7 (lvalue-assignment-result.c, exit status 223).

Related: Same search as above; none.

Suspected cause: As above: the assignment's value stays the left operand's place, without `BUSTER_TAPE_VALUE_TEMPORARY`.

## 3. [CONTRACT (error-level wrong-accept)] A statement expression's value is taken as an lvalue: `({ y; }) = 9`, `&({ y; })`, `({ struct S s = {1}; s; }).a = 1`, `({ int x = 1; x; })++`

Repro `build/tapehunt/findings/expr/lvalue-statement-expression.c`:

```c
struct S { int a; };
int h(int y)
{
    ({ y; }) = 9;
    return y;
}
void k(int y)
{
    int *p = &({ y; });
    (void)p;
}
void m(void)
{
    ({ struct S s = { 1 }; s; }).a = 1;
    ({ int x = 1; x; })++;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c lvalue-statement-expression.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c lvalue-statement-expression.c -o n.o; echo rc=$?
lvalue-statement-expression.c:4:14: error: expression is not assignable
lvalue-statement-expression.c:9:14: error: cannot take the address of an rvalue of type 'int'
lvalue-statement-expression.c:14:36: error: expression is not assignable
lvalue-statement-expression.c:15:24: error: expression is not assignable
rc=1
$ clang -c lvalue-statement-expression.c -o c.o; echo rc=$?
lvalue-statement-expression.c:4:14: error: expression is not assignable
lvalue-statement-expression.c:9:14: error: cannot take the address of an rvalue of type 'int'
lvalue-statement-expression.c:14:36: error: expression is not assignable
lvalue-statement-expression.c:15:24: error: expression is not assignable
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `({ int x = 1; x; }) = 2`, `... ++`, `++({...})`, `({...}) += 2`, `({ y; }) = 2` (assigns the parameter: `h(3)` returned 9),
`({ *y; }) = 2`, `&({ y; })`, `&({ struct S s = { 1 }; s; })`, `&({ ... s; }).a`, `({ ... s; }).a = 1`, `({ ... s; }) = t`.
(`({ struct S s; s; }).a[0] = 1` on an array member is accepted by clang too.)

Related: None found.

Suspected cause: The last statement's value is handed on as its place; nothing marks it a temporary.

## 4. [CONTRACT (error-level wrong-accept)] File scope `int x; int *p = &++x;` compiles: the object holds `p = &x` and `x` is never incremented

Repro `build/tapehunt/findings/expr/lvalue-static-initializer.c`:

```c
int x;
int *p = &++x;
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c lvalue-static-initializer.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c lvalue-static-initializer.c -o n.o; echo rc=$?
lvalue-static-initializer.c:2:10: error: cannot take the address of an rvalue of type 'int'
rc=1
$ clang -c lvalue-static-initializer.c -o c.o; echo rc=$?
lvalue-static-initializer.c:2:10: error: cannot take the address of an rvalue of type 'int'
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: The same shape as `&++x` in a function, but in a static initializer, where the object's relocation is `R_X86_64_64 x + 0`
(lvalue-assignment-result.c prints it: `p == &x`, `x == 0`).

Related: None found.

Suspected cause: As lvalue-increment-result.c; the static initializer then takes the place's address as an address constant.

## 5. [CONTRACT (error-level wrong-accept)] `va_arg`'s value is taken as an lvalue (`va_arg(ap, int) = 1`, `&va_arg(ap, int)`, `va_arg(ap, int)++`, `va_arg(ap, struct S).a = 1`), and `va_arg(ap, struct I)` of an incomplete record compiles

Repro `build/tapehunt/findings/expr/lvalue-va-arg.c`:

```c
#include <stdarg.h>
struct I;
int *f(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    va_arg(ap, int) = 1;
    int *p = &va_arg(ap, int);
    va_end(ap);
    return p;
}
void g(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    (void)va_arg(ap, struct I);
    va_end(ap);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c lvalue-va-arg.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c lvalue-va-arg.c -o n.o; echo rc=$?
lvalue-va-arg.c:7:21: error: expression is not assignable
lvalue-va-arg.c:8:14: error: cannot take the address of an rvalue of type 'int'
lvalue-va-arg.c:16:11: error: incomplete type is not permitted here
rc=1
$ clang -c lvalue-va-arg.c -o c.o; echo rc=$?
lvalue-va-arg.c:7:21: error: expression is not assignable
lvalue-va-arg.c:8:14: error: cannot take the address of an rvalue of type 'int'
lvalue-va-arg.c:16:22: error: second argument to 'va_arg' is of incomplete type 'struct I'
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Leaves correctly: `va_arg(ap, void)`, `va_arg(ap, int[])`, `va_arg(ap, int(void))`.

Related: None found. (-Wvarargs for `va_arg(ap, short)` is in the README's already-found list.)

Suspected cause: As above for the lvalue; the incomplete-record operand has no completeness test.

## 6. [CONTRACT (error-level wrong-accept)] The right operand of `1 ||` / `0 &&` may be a struct, a union or void: `return 1 || s;`, `return 0 && v();`

Repro `build/tapehunt/findings/expr/logical-dead-operand-not-scalar.c`:

```c
struct S { int a; };
void v(void);
int f(struct S s)
{
    return 1 || s;
}
int g(void)
{
    return 0 && v();
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c logical-dead-operand-not-scalar.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c logical-dead-operand-not-scalar.c -o n.o; echo rc=$?
logical-dead-operand-not-scalar.c:5:14: error: invalid operands to binary expression ('int' and 'struct S')
logical-dead-operand-not-scalar.c:9:14: error: invalid operands to binary expression ('int' and 'void')
rc=1
$ clang -c logical-dead-operand-not-scalar.c -o c.o; echo rc=$?
logical-dead-operand-not-scalar.c:5:14: error: invalid operands to binary expression ('int' and 'struct S')
logical-dead-operand-not-scalar.c:9:14: error: invalid operands to binary expression ('int' and 'void')
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `1 || s`, `0 && s` (struct and union), `1 || v()`, `0 && v()` (void call), also as an expression statement (`1 || v();`).
Leaves correctly: the live forms (`0 || s`, `1 && s`, `x || s`, `s || 1`, `x || v()`) and every other error tried inside the dead
operand (`1 || !s`, `1 || s + 1`, `1 || *x`, `1 || x.a`, `1 || (y % 2)` with float, `0 && (x = y)` with distinct pointers...).

Related: None found. #3820 moved the left operand's class test to the operator (c_tape_expr.c:5653).

Suspected cause: c_tape_expr.c:5660 tests the left operand; with a constant left operand that decides the result the right operand's class is not tested (the test at 4943 is not reached for the skipped operand).

## 7. [CONTRACT (error-level wrong-accept)] An lvalue of incomplete struct/union type converted to a value: `(void)*p;` and `(void)gi;` with `struct I` never completed

Repro `build/tapehunt/findings/expr/incomplete-type-value.c`:

```c
struct I;
extern struct I gi;
void f(struct I *p)
{
    (void)*p;
}
void g(void)
{
    (void)gi;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c incomplete-type-value.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c incomplete-type-value.c -o n.o; echo rc=$?
incomplete-type-value.c:5:10: error: incomplete type is not permitted here
incomplete-type-value.c:9:10: error: incomplete type is not permitted here
rc=1
$ clang -c incomplete-type-value.c -o c.o; echo rc=$?
incomplete-type-value.c:5:11: error: incomplete type 'struct I' where a complete type is required
incomplete-type-value.c:9:11: error: incomplete type 'struct I' where a complete type is required
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `(void)*p`, `(void)*(p)`, `(void)(*p)`, `(void)**pp`, `(void)(1 ? *p : *p)`, `(void)gi` (extern incomplete object), struct and union.
Leaves correctly: `*p;` (unused value), `p[0]`, `p->a`, `sizeof(*p)`, `*p = *q`, `(1, *p)`, a variadic argument, `p + 1`, `p++`, `p - q`.
Accepted by clang too (no conversion): `(void)&*p`, `(void)&gi`, `_Generic(*p, default: 1)`, `__typeof__(*p)`.

Related: #4105 (closed) covered arithmetic on pointers to incomplete structs, not the cast to void.

Suspected cause: A cast to `void` discards the operand without the completeness test the other uses make.

## 8. [CONTRACT (error-level wrong-accept)] A cast from one struct/union type to another compiles: `(struct A)b`, `(union U)b` (b's type is no member of U), `(struct C)b` with C incomplete

Repro `build/tapehunt/findings/expr/cast-between-structs.c`:

```c
struct A { int a; };
struct B { int a; };
union U { int a; struct A s; };
struct A f(struct B v)
{
    return (struct A)v;
}
union U g(struct B v)
{
    return (union U)v;
}
void h(struct B v)
{
    (void)(struct C)v;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c cast-between-structs.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c cast-between-structs.c -o n.o; echo rc=$?
cast-between-structs.c:6:12: error: used type 'struct A' where arithmetic or pointer type is required
cast-between-structs.c:10:12: error: cast to union type from type 'struct B' not present in union
cast-between-structs.c:14:20: error: incomplete type is not permitted here
rc=1
$ clang -c cast-between-structs.c -o c.o; echo rc=$?
cast-between-structs.c:6:12: error: used type 'struct A' where arithmetic or pointer type is required
cast-between-structs.c:10:12: error: cast to union type from type 'struct B' not present in union
cast-between-structs.c:14:11: error: cast to incomplete type 'struct C'
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `(struct A)v` with v a `struct B`, a `union U`, `*ptr`, a call's result, a compound literal; as an initializer, an assignment's
right side, an argument, a return value, `((struct A)v).a`; `(union U)v` where no member of U has v's type; `(struct C)v` of an undefined tag.
Leaves correctly: `(struct A)v;` as a statement (unused value), a scalar operand (`(struct A)intvar`, `(struct A)ptr`), `(int)structvar`,
`(union U)floatvar`, `(struct A)voidcall()`. Valid and kept: the same type, its typedef, its const form, a GNU cast to union of a member's type.

Related: #4102 (closed) covered `struct A a = b` without a cast.

Suspected cause: c_tape_expr.c:4894: `!(to == TAPE_CLASS_RECORD && from == TAPE_CLASS_RECORD)` lets any record-to-record cast through without comparing the two record types.

## 9. [CONTRACT (error-level wrong-accept)] A plain function pointer converts to a pointer to a `noreturn` function: initializer, assignment, argument and return all compile (clang: error, incompatible function pointer types)

Repro `build/tapehunt/findings/expr/noreturn-function-pointer.c`:

```c
typedef void (*NR)(void) __attribute__((noreturn));
typedef void (*FP)(void);
void g(NR);
NR f(FP v)
{
    NR x = v;
    g(v);
    x = v;
    return v;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c noreturn-function-pointer.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c noreturn-function-pointer.c -o n.o; echo rc=$?
noreturn-function-pointer.c:6:8: error: incompatible function pointer types initializing 'NR' (aka 'void (*)(void) __attribute__((noreturn))') with an expression of type 'FP' (aka 'void (*)(void)') [-Wincompatible-function-pointer-types]
noreturn-function-pointer.c:7:7: error: incompatible function pointer types passing 'FP' (aka 'void (*)(void)') to parameter of type 'NR' (aka 'void (*)(void) __attribute__((noreturn))') [-Wincompatible-function-pointer-types]
noreturn-function-pointer.c:8:7: error: incompatible function pointer types assigning to 'NR' (aka 'void (*)(void) __attribute__((noreturn))') from 'FP' (aka 'void (*)(void)') [-Wincompatible-function-pointer-types]
noreturn-function-pointer.c:9:12: error: incompatible function pointer types returning 'FP' (aka 'void (*)(void)') from a function with result type 'NR' (aka 'void (*)(void) __attribute__((noreturn))') [-Wincompatible-function-pointer-types]
rc=1
$ clang -c noreturn-function-pointer.c -o c.o; echo rc=$?
noreturn-function-pointer.c:6:8: error: incompatible function pointer types initializing 'NR' (aka 'void (*)(void) __attribute__((noreturn))') with an expression of type 'FP' (aka 'void (*)(void)') [-Wincompatible-function-pointer-types]
noreturn-function-pointer.c:7:7: error: incompatible function pointer types passing 'FP' (aka 'void (*)(void)') to parameter of type 'NR' (aka 'void (*)(void) __attribute__((noreturn))') [-Wincompatible-function-pointer-types]
noreturn-function-pointer.c:8:7: error: incompatible function pointer types assigning to 'NR' (aka 'void (*)(void) __attribute__((noreturn))') from 'FP' (aka 'void (*)(void)') [-Wincompatible-function-pointer-types]
noreturn-function-pointer.c:9:12: error: incompatible function pointer types returning 'FP' (aka 'void (*)(void)') from a function with result type 'NR' (aka 'void (*)(void) __attribute__((noreturn))') [-Wincompatible-function-pointer-types]
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `typedef void (*NR)(void) __attribute__((noreturn)); typedef void (*FP)(void);` and an `FP` value used as an `NR`: kept in 27 contexts of
the pointer-conversion matrix (local/static/global-in-function initializer, array and struct initializers, compound literal, plain and chained
assignment, element and member assignment, argument (direct, second, to a static function, through a function pointer, variadic prototype's fixed
parameter), return, conditional arm, statement expression's value). The other direction (NR to FP) is valid and quiet.

Related: None found (searched `tape noreturn function pointer`).

Suspected cause: The pointer-compatibility test ignores the pointee function type's noreturn; clang makes dropping it legal and adding it an error.

## 10. [CONTRACT (error-level wrong-accept)] A builtin redeclared with another type, or defined, compiles: `int __builtin_popcount(int);`, `long __builtin_expect(long a, long b) { ... }`, `void __builtin_va_start(int);`

Repro `build/tapehunt/findings/expr/builtin-redeclared.c`:

```c
int __builtin_popcount(int);
long __builtin_expect(long a, long b)
{
    return a + b;
}
void __builtin_va_start(int);
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c builtin-redeclared.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c builtin-redeclared.c -o n.o; echo rc=$?
builtin-redeclared.c:1:5: error: conflicting types for '__builtin_popcount'
builtin-redeclared.c:2:6: error: definition of builtin function '__builtin_expect'
builtin-redeclared.c:6:6: error: cannot redeclare builtin function '__builtin_va_start'
rc=1
$ clang -c builtin-redeclared.c -o c.o; echo rc=$?
builtin-redeclared.c:1:5: error: conflicting types for '__builtin_popcount'
builtin-redeclared.c:2:6: error: definition of builtin function '__builtin_expect'
builtin-redeclared.c:6:6: error: cannot redeclare builtin function '__builtin_va_start'
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `int __builtin_popcount(int)`, a definition of `__builtin_popcount`/`__builtin_expect`, `int __builtin_memcpy(void)`,
`double __builtin_fabs(float)`, `void __builtin_unreachable(int)`, `void __builtin_va_start(int)`.
Quiet in clang and kept: the matching prototype (`int __builtin_popcount(unsigned)`).
BOTH-ACCEPT (neither buster path refuses; clang errors): `int __builtin_abs(long);`, `int __builtin_strlen;`, `extern int __builtin_trap;`, `int __builtin_bswap32;`.

Related: None found (searched `tape redeclare builtin`). Declarations are outside my area; recorded because the builtin batch met it.

Suspected cause: A declaration whose name is a builtin's is taken as an ordinary external declaration.

## 11. [CONTRACT (error-level wrong-accept)] `__builtin_exit(3)`, `__builtin__exit(x)`, `__builtin__Exit(x)` compile to calls of `exit`/`_exit`/`_Exit`; clang has no such builtins (`use of unknown builtin`)

Repro `build/tapehunt/findings/expr/builtin-exit.c`:

```c
int main(void)
{
    __builtin_exit(3);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c builtin-exit.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c builtin-exit.c -o n.o; echo rc=$?
builtin-exit.c:3:5: error: use of unknown builtin '__builtin_exit' [-Wimplicit-function-declaration]
rc=1
$ clang -c builtin-exit.c -o c.o; echo rc=$?
builtin-exit.c:3:5: error: use of unknown builtin '__builtin_exit' [-Wimplicit-function-declaration]
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: The linked program exits with 3. `__builtin_quick_exit`, `__builtin_nope` leave correctly.

Related: #4253 (open: library builtins, step 2) is the area; docs/commands/tape.md:1215 says `__builtin_X` of a library function X is a call of X.

Suspected cause: `tape_cc_builtin_library` / `tape_cc_builtin_late` (c_tape_builtins.c) accept `__builtin_X` for every X in the driver's library prototype table; clang's Builtins.def has `exit`, `_exit`, `_Exit` as library builtins only (no `__builtin_` spelling).

## 12. [CONTRACT (error-level wrong-accept)] `__builtin_isalpha`, `__builtin_toupper`, `__builtin_strtol` and 34 more `__builtin_X` names clang doesn't have compile as calls of X

Repro `build/tapehunt/findings/expr/builtin-unknown-library-names.c`:

```c
int f(int c)
{
    return __builtin_isalpha(c) + __builtin_toupper(c);
}
long g(const char *s)
{
    return __builtin_strtol(s, 0, 10);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c builtin-unknown-library-names.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c builtin-unknown-library-names.c -o n.o; echo rc=$?
builtin-unknown-library-names.c:3:12: error: use of unknown builtin '__builtin_isalpha' [-Wimplicit-function-declaration]
builtin-unknown-library-names.c:3:35: error: use of unknown builtin '__builtin_toupper' [-Wimplicit-function-declaration]
builtin-unknown-library-names.c:7:12: error: use of unknown builtin '__builtin_strtol' [-Wimplicit-function-declaration]
rc=1
$ clang -c builtin-unknown-library-names.c -o c.o; echo rc=$?
builtin-unknown-library-names.c:3:12: error: use of unknown builtin '__builtin_isalpha' [-Wimplicit-function-declaration]
builtin-unknown-library-names.c:3:35: error: use of unknown builtin '__builtin_toupper' [-Wimplicit-function-declaration]
builtin-unknown-library-names.c:7:12: error: use of unknown builtin '__builtin_strtol' [-Wimplicit-function-declaration]
rc=1
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept (clang and `--no-tape`: `use of unknown builtin`): _Exit _exit aligned_alloc exit finite finitef fopen fread fwrite isalnum isalpha isblank
iscntrl isdigit isgraph islower isprint ispunct isspace isupper isxdigit memalign memccpy strerror strlcat strlcpy strtod strtof strtok strtol strtold
strtoll strtoul strtoull strxfrm tolower toupper (37 of the 339 library names tried with matching arguments). The rest either are real clang
builtins or leave.

Related: #4253 (open); docs/commands/tape.md:1215. Same finding as builtin-exit.c.

Suspected cause: As builtin-exit.c: the driver's library prototype table has more names than clang's `__builtin_` set.

## 13. [CONTRACT] `(void)*p;` with `void *p`: -Wvoid-ptr-dereference missed

Repro `build/tapehunt/findings/expr/void-pointer-dereference.c`:

```c
void f(void *p)
{
    (void)*p;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c void-pointer-dereference.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c void-pointer-dereference.c -o n.o; echo rc=$?
void-pointer-dereference.c:3:11: warning: ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]
rc=0
$ clang -c void-pointer-dereference.c -o c.o; echo rc=$?
void-pointer-dereference.c:3:11: warning: ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `*p;` alone leaves (unused value). Only the cast-to-void form was found kept.

Related: None found.

Suspected cause: Same site as incomplete-type-value.c: the dereference's operand type is not looked at when the value is cast to void.

## 14. [CONTRACT] `q ? p : c` with `void *p` and a function pointer `c`: -Wpointer-type-mismatch missed

Repro `build/tapehunt/findings/expr/conditional-void-function-pointer.c`:

```c
typedef void Fn(void);
void *f(void *p, Fn *c, int q)
{
    return q ? p : c;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c conditional-void-function-pointer.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c conditional-void-function-pointer.c -o n.o; echo rc=$?
conditional-void-function-pointer.c:4:14: warning: pointer type mismatch ('void *' and 'Fn *' (aka 'void (*)(void)')) [-Wpointer-type-mismatch]
rc=0
$ clang -c conditional-void-function-pointer.c -o c.o; echo rc=$?
conditional-void-function-pointer.c:4:14: warning: pointer type mismatch ('void *' and 'Fn *' (aka 'void (*)(void)')) [-Wpointer-type-mismatch]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept in both arm orders, as a return value, an argument, a cast operand, with `const void *`, `int (*)(int)`, a function designator
(`q ? p : f`, `q ? p : &f`) and a constant condition (`1 ? p : c`). `int *` against a function pointer leaves correctly.
(`p == c`, `p = c`, `c = p` are quiet in clang.)

Related: #4333 (closed) added the conditional's pointer type mismatch; this is the `void *` against function pointer case it left.

Suspected cause: The conditional takes `void *` as compatible with every pointer; clang allows only object pointers there.

## 15. [CONTRACT] -Wgnu-folding-constant missed for a file-scope or static array bound that folds but is no integer constant expression: `int ga[1 ? 2 : n];`

Repro `build/tapehunt/findings/expr/gnu-folding-constant.c`:

```c
extern int n;
int ga[1 ? 2 : n];
int gb[1 + (0 && n)];
int gc[(long)(char *)1];
int f(int x)
{
    static int s[1 ? 2 : n];
    return s[0] + x;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c gnu-folding-constant.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c gnu-folding-constant.c -o n.o; echo rc=$?
gnu-folding-constant.c:2:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
gnu-folding-constant.c:3:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
gnu-folding-constant.c:4:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
gnu-folding-constant.c:7:16: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
rc=0
$ clang -c gnu-folding-constant.c -o c.o; echo rc=$?
gnu-folding-constant.c:2:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
gnu-folding-constant.c:3:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
gnu-folding-constant.c:4:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
gnu-folding-constant.c:7:16: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `int ga[1 ? 2 : n]`, `[0 ? n : 2]`, `[1 || n]`, `[0 && n]`, `[1 + (0 && n)]`, `[sizeof(n) ? 2 : n]`, `[1 ? 2 : k]` (static const int k),
`[1 ? 2 : g++]`, `[1 ? 2 : g()]`, `[(long)(char *)1]`, and `static int s[1 ? 2 : n]` in a function.
Leaves correctly: a struct member's bound, `int ga[k]` (static const), `["a"[0]]`, `[(int)(1.5 + 1)]`, `[&*(int *)4 ? 1 : 2]`.
Quiet in clang and kept: `int g = 1 ? 2 : n;`, `case 1 ? 2 : n:`, `_Static_assert(1 || n, "x")`, `[(int)1.5]`.

Related: None found (searched `tape gnu-folding-constant`).

Suspected cause: The bound's fold drops the dead operand before anything asks whether it was a constant expression.

## 16. [CONTRACT] `%hhd` (and `%hhi %hhu %hho %hhx %hhX`) with a `short` argument: -Wformat missed

Repro `build/tapehunt/findings/expr/fmt-hh-short.c`:

```c
int printf(const char *, ...);
void f(short a, unsigned short b) { printf("%hhd %hhu\n", a, b); }
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c fmt-hh-short.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c fmt-hh-short.c -o n.o; echo rc=$?
fmt-hh-short.c:2:59: warning: format specifies type 'char' but the argument has type 'short' [-Wformat]
fmt-hh-short.c:2:62: warning: format specifies type 'unsigned char' but the argument has type 'unsigned short' [-Wformat]
rc=0
$ clang -c fmt-hh-short.c -o c.o; echo rc=$?
fmt-hh-short.c:2:59: warning: format specifies type 'char' but the argument has type 'short' [-Wformat]
fmt-hh-short.c:2:62: warning: format specifies type 'unsigned char' but the argument has type 'unsigned short' [-Wformat]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept for `short`, `unsigned short`, `int16_t`, `char16_t`, a `short` bit-field and a 2-byte packed enum, in any expression of those types;
through printf, fprintf, sprintf, snprintf, dprintf, `__builtin_printf` and a user function with `format(printf, ...)`.
Quiet in clang and kept: `%hhd` with `int` or `char`, `%hd` with `int` or `char`.

Related: #4382 (closed) is the fprintf stream case. docs/commands/tape.md:1547-1557 ("Formats") claims clang's rules.

Suspected cause: c_tape_expr.c:1293 `integer_wants[7] = {'i','i','i','l','L','L','l'}`: `hh` and `h` both want 'i', which `tape_cc_format_takes` (1037) answers for every integer class narrower than long.

## 17. [CONTRACT] `%lc` with a `_Bool` argument, and `%c` with a `_Bool` bit-field: -Wformat ("argument has boolean value") missed

Repro `build/tapehunt/findings/expr/fmt-lc-bool.c`:

```c
int printf(const char *, ...);
void f(_Bool a) { printf("%lc\n", a); }
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c fmt-lc-bool.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c fmt-lc-bool.c -o n.o; echo rc=$?
fmt-lc-bool.c:2:35: warning: using '%lc' format specifier, but argument has boolean value [-Wformat]
rc=0
$ clang -c fmt-lc-bool.c -o c.o; echo rc=$?
fmt-lc-bool.c:2:35: warning: using '%lc' format specifier, but argument has boolean value [-Wformat]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Plain `%c` with a `_Bool` object leaves correctly (the docs' "`%c` of a `_Bool`").

Related: docs/commands/tape.md:1547-1557.

Suspected cause: c_tape_expr.c:1333 sets `character` only for size 0 (plain `%c`), and the test at 1363 is `tape_cc_class(...) == TAPE_CLASS_BOOL`, which a `_Bool` bit-field's class (BITFIELD) doesn't meet.

## 18. [CONTRACT] A bit-field declared `long`/`long long` passed to `%d %u %x %c %hd %i`: -Wformat missed

Repro `build/tapehunt/findings/expr/fmt-long-bitfield.c`:

```c
int printf(const char *, ...);
struct S { long a : 33; unsigned long b : 40; };
void f(struct S *s) { printf("%d %u\n", s->a, s->b); }
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c fmt-long-bitfield.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c fmt-long-bitfield.c -o n.o; echo rc=$?
fmt-long-bitfield.c:3:41: warning: format specifies type 'int' but the argument has type 'long' [-Wformat]
fmt-long-bitfield.c:3:47: warning: format specifies type 'unsigned int' but the argument has type 'unsigned long' [-Wformat]
rc=0
$ clang -c fmt-long-bitfield.c -o c.o; echo rc=$?
fmt-long-bitfield.c:3:41: warning: format specifies type 'int' but the argument has type 'long' [-Wformat]
fmt-long-bitfield.c:3:47: warning: format specifies type 'unsigned int' but the argument has type 'unsigned long' [-Wformat]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Clang warns too for widths over 32 (`long a:33`, `unsigned long:40`, `long:64`, `long long:40`). For `long a:9`, `long:32`, `unsigned long:31/32`
only the full pipeline warns (clang promotes them to int): still kept by tape against the full pipeline.

Related: docs/commands/tape.md:1547-1557.

Suspected cause: c_tape_expr.c:1037: want 'i' accepts every `TAPE_CLASS_BITFIELD` argument, whatever its declared type and width.

## 19. [CONTRACT] A format string behind a cast is not checked: `printf((const char *)"%d\n", 1L)`

Repro `build/tapehunt/findings/expr/fmt-cast-literal.c`:

```c
int printf(const char *, ...);
void f(long v) { printf((const char *)"%d\n", v); }
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c fmt-cast-literal.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c fmt-cast-literal.c -o n.o; echo rc=$?
fmt-cast-literal.c:2:47: warning: format specifies type 'int' but the argument has type 'long' [-Wformat]
rc=0
$ clang -c fmt-cast-literal.c -o c.o; echo rc=$?
fmt-cast-literal.c:2:47: warning: format specifies type 'int' but the argument has type 'long' [-Wformat]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept with `(const char *)`, `(char *)`, `(void *)`, a double cast, a typedef'd cast and a gettext-style macro (`#define _(s) ((const char *)(s))`);
missed: -Wformat, -Wformat-extra-args, -Wformat-insufficient-args, -Wformat-invalid-specifier, an embedded NUL; printf, sprintf, vprintf and user
format functions alike.

Related: docs/commands/tape.md:1547-1557: "a format that isn't a literal is `-Wformat-security`'s without data arguments".

Suspected cause: c_tape_expr.c:1201-1204: a format operand that `tape_cc_string_literal` (974-978) doesn't take as a literal only bails for -Wformat-security (no data argument); with data arguments nothing is checked. Clang looks through casts.

## 20. [CONTRACT] A conditional-operator format is not checked: `printf(c ? "%d\n" : "%ld\n", v)`

Repro `build/tapehunt/findings/expr/fmt-conditional.c`:

```c
int printf(const char *, ...);
void f(int c, long v) { printf(c ? "%d\n" : "%ld\n", v); }
void g(int c, long v) { printf(c ? "%ld\n" : "%ld %d\n", v); }
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c fmt-conditional.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c fmt-conditional.c -o n.o; echo rc=$?
fmt-conditional.c:2:54: warning: format specifies type 'int' but the argument has type 'long' [-Wformat]
fmt-conditional.c:3:52: warning: more '%' conversions than data arguments [-Wformat-insufficient-args]
rc=0
$ clang -c fmt-conditional.c -o c.o; echo rc=$?
fmt-conditional.c:2:54: warning: format specifies type 'int' but the argument has type 'long' [-Wformat]
fmt-conditional.c:3:52: warning: more '%' conversions than data arguments [-Wformat-insufficient-args]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept with variable and constant conditions (`1 ? ... : ...`, `sizeof(long) == 4 ? ...`), nested and parenthesised conditionals, `!c`,
`__builtin_expect(c, 0) ? ...`, concatenated literal arms, one arm a null pointer; every format diagnostic is missed when a data argument is there.
Without a data argument the unit leaves (-Wformat-security).

Related: #4333's conditional work is about types, not formats.

Suspected cause: Same site as fmt-cast-literal.c: clang checks each arm of a conditional format.

## 21. [CONTRACT] `format(printf, ...)` on a function-pointer variable: calls through it are not checked

Repro `build/tapehunt/findings/expr/fmt-attribute-function-pointer.c`:

```c
void (*log_fn)(const char *, ...) __attribute__((format(printf, 1, 2)));
void f(long v) { log_fn("%d\n", v); }
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c fmt-attribute-function-pointer.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c fmt-attribute-function-pointer.c -o n.o; echo rc=$?
fmt-attribute-function-pointer.c:2:33: warning: format specifies type 'int' but the argument has type 'long' [-Wformat]
rc=0
$ clang -c fmt-attribute-function-pointer.c -o c.o; echo rc=$?
fmt-attribute-function-pointer.c:2:33: warning: format specifies type 'int' but the argument has type 'long' [-Wformat]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept for a global, extern, static, const, parameter and local pointer, the attribute before or after the declarator; missed: -Wformat,
insufficient and extra arguments, -Wformat-security, invalid specifier. A struct member's or a typedef's pointer: neither buster path warns (BOTH-SILENT).

Related: docs/commands/tape.md:1447 says format is "a function's or a pointer to one's".

Suspected cause: Format marks are kept per function symbol (`cc->format_syms`, `tape_cc_call_record`, c_tape_cc.c:3570-3620, 4463-4465); a call through a pointer object has no mark to find.

## 22. [CONTRACT] -Wimplicit-const-int-float-conversion missed for an integer constant as an operand of arithmetic, compound assignment and (double) comparison: `x + 16777217`, `*x += 16777217`, `d < 9007199254740993`

Repro `build/tapehunt/findings/expr/const-int-float-operand.c`:

```c
float f(float x)
{
    return x + 16777217;
}
void g(float *x)
{
    *x += 16777217;
}
int h(double d)
{
    return d < 9007199254740993;
}
int k(float x)
{
    if (x != 2147483647)
    {
        return 1;
    }
    return 0;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c const-int-float-operand.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c const-int-float-operand.c -o n.o; echo rc=$?
const-int-float-operand.c:3:16: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]
const-int-float-operand.c:7:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]
const-int-float-operand.c:11:16: warning: implicit conversion from 'long' to 'double' changes value from 9007199254740993 to 9007199254740992 [-Wimplicit-const-int-float-conversion]
const-int-float-operand.c:15:14: warning: implicit conversion from 'int' to 'float' changes value from 2147483647 to 2147483648 [-Wimplicit-const-int-float-conversion]
rc=0
$ clang -c const-int-float-operand.c -o c.o; echo rc=$?
const-int-float-operand.c:3:16: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]
const-int-float-operand.c:7:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]
const-int-float-operand.c:11:16: warning: implicit conversion from 'long' to 'double' changes value from 9007199254740993 to 9007199254740992 [-Wimplicit-const-int-float-conversion]
const-int-float-operand.c:15:14: warning: implicit conversion from 'int' to 'float' changes value from 2147483647 to 2147483648 [-Wimplicit-const-int-float-conversion]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Extends the known `float x; x == 16777217`. Kept: float with `+ - * /` and 16777217 (also `L`, `u`, negative, 2147483647, `__INT_MAX__`),
`+=`, `*=`, comparisons in `if`, `&&`, `__builtin_expect`; double with 9007199254740993 and 0x7fffffffffffffffL. Initializer, assignment,
argument and return contexts leave correctly.

Related: The README's known finding (`x == 16777217`).

Suspected cause: The check runs where a value converts to a declared type (assignment-like contexts), not in the usual arithmetic conversions of a binary operator.

## 23. [CONTRACT] -Wliteral-conversion missed for a floating literal in the dead arm of a constant conditional: `int x = 1 ? 0 : 1.5;`

Repro `build/tapehunt/findings/expr/literal-conversion-dead-arm.c`:

```c
int x = 1 ? 0 : 1.5;
char f(void)
{
    return 0 ? 2.5 : 1;
}
void g(void)
{
    _Bool x = 1 ? 1 : 5;
    (void)x;
}
void h(void)
{
    int x = 0 && 1 << 40;
    (void)x;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c literal-conversion-dead-arm.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c literal-conversion-dead-arm.c -o n.o; echo rc=$?
literal-conversion-dead-arm.c:1:17: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]
literal-conversion-dead-arm.c:4:16: warning: implicit conversion from 'double' to 'char' changes value from 2.5 to 2 [-Wliteral-conversion]
literal-conversion-dead-arm.c:8:15: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true' [-Wtautological-constant-compare]
literal-conversion-dead-arm.c:13:20: warning: converting the result of '<<' to a boolean always evaluates to true [-Wtautological-constant-compare]
rc=0
$ clang -c literal-conversion-dead-arm.c -o c.o; echo rc=$?
literal-conversion-dead-arm.c:1:17: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]
literal-conversion-dead-arm.c:4:16: warning: implicit conversion from 'double' to 'char' changes value from 2.5 to 2 [-Wliteral-conversion]
literal-conversion-dead-arm.c:8:15: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true' [-Wtautological-constant-compare]
literal-conversion-dead-arm.c:13:20: warning: converting the result of '<<' to a boolean always evaluates to true [-Wtautological-constant-compare]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept for int, char, `_Bool`, unsigned, long, short and unsigned char targets, at file scope and in a `return`.

Related: None found.

Suspected cause: The dead arm is dropped before the conversion to the target type is checked; clang checks both arms' literals.

## 24. [CONTRACT] -Wnon-literal-null-conversion missed: `int *x = (1 - 1);`, `return (1 - 1);`, `*p = (2 - 2);`, `int *y = 1 ? 0 : 5;`

Repro `build/tapehunt/findings/expr/non-literal-null.c`:

```c
int *x = (1 - 1);
int *f(void)
{
    return (1 - 1);
}
void g(int **p)
{
    *p = (2 - 2);
}
int *h(void)
{
    int *y = 1 ? 0 : 5;
    return y;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c non-literal-null.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c non-literal-null.c -o n.o; echo rc=$?
non-literal-null.c:1:10: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]
non-literal-null.c:4:12: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]
non-literal-null.c:8:10: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]
non-literal-null.c:12:14: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]
rc=0
$ clang -c non-literal-null.c -o c.o; echo rc=$?
non-literal-null.c:1:10: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]
non-literal-null.c:4:12: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]
non-literal-null.c:8:10: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]
non-literal-null.c:12:14: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `(1 - 1)` kept in about 45 contexts of the constant matrix (assignment, initializer, file-scope initializer, argument, return, struct and
array initializers, compound literal, through a macro). `(char)0` in dead code, a dead conditional arm and a `_Generic` arm; `1 ? 0 : 5`,
`1 ? 0 : 'a'`, `1 ? 0 : 0L`.

Related: None found.

Suspected cause: Any integer constant expression of value 0 is taken as a null pointer constant silently; clang warns unless it is a literal 0.

## 25. [CONTRACT] -Wliteral-conversion missed for a floating literal as a `&&`/`||` operand: `x && 1.5`, `x || 2.0f`

Repro `build/tapehunt/findings/expr/literal-conversion-logical.c`:

```c
int f(int x)
{
    return x && 1.5;
}
int g(int x)
{
    return x || 2.0f;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c literal-conversion-logical.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c literal-conversion-logical.c -o n.o; echo rc=$?
literal-conversion-logical.c:3:17: warning: implicit conversion from 'double' to '_Bool' changes value from 1.5 to true [-Wliteral-conversion]
literal-conversion-logical.c:7:17: warning: implicit conversion from 'float' to '_Bool' changes value from 2 to true [-Wliteral-conversion]
rc=0
$ clang -c literal-conversion-logical.c -o c.o; echo rc=$?
literal-conversion-logical.c:3:17: warning: implicit conversion from 'double' to '_Bool' changes value from 1.5 to true [-Wliteral-conversion]
literal-conversion-logical.c:7:17: warning: implicit conversion from 'float' to '_Bool' changes value from 2 to true [-Wliteral-conversion]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Related: None found.

Suspected cause: The operand's conversion to a truth value is not a checked conversion.

## 26. [CONTRACT] A `warn_unused_result` call as an unused conditional arm or logical operand: `c ? g() : 0;`, `c ? 0 : g();`, `c && g();`, `c || g();`

Repro `build/tapehunt/findings/expr/unused-result-conditional.c`:

```c
int g(void) __attribute__((warn_unused_result));
void f(int c)
{
    c ? g() : 0;
}
void h(int c)
{
    c ? 0 : g();
}
void k(int c)
{
    c && g();
}
void m(int c)
{
    c || g();
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c unused-result-conditional.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c unused-result-conditional.c -o n.o; echo rc=$?
unused-result-conditional.c:4:15: warning: expression result unused [-Wunused-value]
unused-result-conditional.c:8:13: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-result-conditional.c:12:7: warning: expression result unused [-Wunused-value]
unused-result-conditional.c:16:7: warning: expression result unused [-Wunused-value]
rc=0
$ clang -c unused-result-conditional.c -o c.o; echo rc=$?
unused-result-conditional.c:4:15: warning: expression result unused [-Wunused-value]
unused-result-conditional.c:8:13: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-result-conditional.c:12:7: warning: expression result unused [-Wunused-value]
unused-result-conditional.c:16:7: warning: expression result unused [-Wunused-value]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: clang: -Wunused-value for `c ? g() : 0;` and `(c ? g() : 0);`, -Wunused-result for `c ? 0 : g();`, `c ? g() : g();`, `c && g();`, `c || g();`.
`[[nodiscard]]` callees leave correctly.

Related: None found.

Suspected cause: The discarded-value test looks at the statement's last call (docs/commands/tape.md:1398, `TapeCC.last`'s effects), not at calls under `?:`, `&&`, `||`.

## 27. [CONTRACT] -Wunused-result / -Wunused-value (pure, const, warn_unused_result callees) and -Wunused-comparison are dropped in code the path sees as unreachable: `return; g();`, `if (0) g();`, `for (;;g()) break;`

Repro `build/tapehunt/findings/expr/unused-in-dead-code.c`:

```c
int p(int) __attribute__((pure));
int g(void) __attribute__((warn_unused_result));
void f(void)
{
    return;
    g();
}
void h(void)
{
    if (0)
    {
        g();
    }
}
void k(void)
{
    for (;; g())
    {
        break;
    }
}
void m(void)
{
    for (;; p(1))
    {
        break;
    }
}
void n(int c)
{
    do
    {
        break;
        c == 1;
    } while (c);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c unused-in-dead-code.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c unused-in-dead-code.c -o n.o; echo rc=$?
unused-in-dead-code.c:6:5: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-in-dead-code.c:12:9: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-in-dead-code.c:17:13: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-in-dead-code.c:24:13: warning: ignoring return value of function declared with pure attribute [-Wunused-value]
unused-in-dead-code.c:34:11: warning: equality comparison result unused [-Wunused-comparison]
rc=0
$ clang -c unused-in-dead-code.c -o c.o; echo rc=$?
unused-in-dead-code.c:6:5: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-in-dead-code.c:12:9: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-in-dead-code.c:17:13: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-in-dead-code.c:24:13: warning: ignoring return value of function declared with pure attribute [-Wunused-value]
unused-in-dead-code.c:34:11: warning: equality comparison result unused [-Wunused-comparison]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: after `return;`, `break;`, `continue;`, `goto l;`, under `if (0)`, in a `switch` body before the first `case`, and in the increment of a
`for` whose body always leaves (`for (;;g()) break;`, `{ return; }`, `goto out;`, `__builtin_unreachable();`). A `for` increment that can be
reached (`for (; c < 4; g()) { c++; }`) leaves correctly. Clang's -Wunused-result and -Wunused-comparison don't depend on reachability
(its plain -Wunused-value for `c + 1;` does, and tape keeps that as clang does).

Related: None found (searched `tape unused-result unreachable`).

Suspected cause: The unused-value test is skipped where the path doesn't emit code.

## 28. [CONTRACT] `(&g)();` with a `warn_unused_result` callee (-Wunused-result) and `(&p)(1);` with a pure callee (-Wunused-value) kept

Repro `build/tapehunt/findings/expr/unused-address-of-callee.c`:

```c
int p(int) __attribute__((pure));
int g(void) __attribute__((warn_unused_result));
void f(void)
{
    (&g)();
}
void h(void)
{
    (&p)(1);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c unused-address-of-callee.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c unused-address-of-callee.c -o n.o; echo rc=$?
unused-address-of-callee.c:5:5: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-address-of-callee.c:9:5: warning: ignoring return value of function declared with pure attribute [-Wunused-value]
rc=0
$ clang -c unused-address-of-callee.c -o c.o; echo rc=$?
unused-address-of-callee.c:5:5: warning: ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]
unused-address-of-callee.c:9:5: warning: ignoring return value of function declared with pure attribute [-Wunused-value]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `g();`, `(g)();` and `(*g)();` leave correctly.

Related: None found.

Suspected cause: The callee reached through `&` is a pointer value, not the function symbol the attribute marks hang on.

## 29. [CONTRACT] `warn_unused_result` on a struct or enum tag: an unused call returning that type is kept (-Wunused-value)

Repro `build/tapehunt/findings/expr/unused-result-tag-attribute.c`:

```c
struct __attribute__((warn_unused_result)) N { int a; };
enum __attribute__((warn_unused_result)) M { M0 };
struct N g(void);
enum M h(void);
void f(void)
{
    g();
    h();
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c unused-result-tag-attribute.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c unused-result-tag-attribute.c -o n.o; echo rc=$?
unused-result-tag-attribute.c:7:5: warning: ignoring return value of type 'N' declared with 'warn_unused_result' attribute [-Wunused-value]
unused-result-tag-attribute.c:8:5: warning: ignoring return value of type 'M' declared with 'warn_unused_result' attribute [-Wunused-value]
rc=0
$ clang -c unused-result-tag-attribute.c -o c.o; echo rc=$?
unused-result-tag-attribute.c:7:5: warning: ignoring return value of type 'N' declared with 'warn_unused_result' attribute [-Wunused-value]
unused-result-tag-attribute.c:8:5: warning: ignoring return value of type 'M' declared with 'warn_unused_result' attribute [-Wunused-value]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `[[nodiscard]]` on the tag leaves correctly. A typedef'd struct with the attribute: neither buster path warns.

Related: docs/commands/tape.md:1744 mentions a `warn_unused_result` typedef.

Suspected cause: The attribute on a record or enum definition isn't carried to calls returning the type.

## 30. [CONTRACT] Unused `rint(c);`, `rintf(d);`, `__builtin_rint(c);`: -Wunused-value missed

Repro `build/tapehunt/findings/expr/unused-rint.c`:

```c
#include <math.h>
void f(double c, float d)
{
    rint(c);
    rintf(d);
    __builtin_rint(c);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c unused-rint.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c unused-rint.c -o n.o; echo rc=$?
unused-rint.c:4:5: warning: ignoring return value of function declared with const attribute [-Wunused-value]
unused-rint.c:5:5: warning: ignoring return value of function declared with const attribute [-Wunused-value]
unused-rint.c:6:5: warning: ignoring return value of function declared with const attribute [-Wunused-value]
rc=0
$ clang -c unused-rint.c -o c.o; echo rc=$?
unused-rint.c:4:5: warning: ignoring return value of function declared with const attribute [-Wunused-value]
unused-rint.c:5:5: warning: ignoring return value of function declared with const attribute [-Wunused-value]
unused-rint.c:6:5: warning: ignoring return value of function declared with const attribute [-Wunused-value]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `nearbyint` and `floor` unused leave correctly; `rintl` is kept too. (`fma(c, c, c);` unused: neither buster path warns.)

Related: docs/commands/tape.md:1242: a const builtin's unused value is -Wunused-value.

Suspected cause: `rint` is missing from the path's list of const library functions.

## 31. [CONTRACT] -Wconstant-logical-operand missed when the constant operand is a `const int` local with a constant initializer: `const int c = 5; return x && c;`

Repro `build/tapehunt/findings/expr/constant-logical-operand-const-variable.c`:

```c
int f(int x)
{
    const int c = 5;
    return x && c;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c constant-logical-operand-const-variable.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c constant-logical-operand-const-variable.c -o n.o; echo rc=$?
constant-logical-operand-const-variable.c:4:14: warning: use of logical '&&' with constant operand [-Wconstant-logical-operand]
rc=0
$ clang -c constant-logical-operand-const-variable.c -o c.o; echo rc=$?
constant-logical-operand-const-variable.c:4:14: warning: use of logical '&&' with constant operand [-Wconstant-logical-operand]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `x && 5` leaves correctly.

Related: None found.

Suspected cause: Clang folds the const variable's value for this warning; the path looks for an immediate.

## 32. [CONTRACT] -Wempty-body missed for `while (c);` / `for (...);` followed by a statement on the same line or a more-indented next line

Repro `build/tapehunt/findings/expr/empty-body-loop.c`:

```c
void g(void);
void f(int c)
{
    while (c);
        g();
}
void h(int c)
{
    for (; c;); g();
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c empty-body-loop.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c empty-body-loop.c -o n.o; echo rc=$?
empty-body-loop.c:4:14: warning: while loop has empty body [-Wempty-body]
empty-body-loop.c:9:15: warning: for loop has empty body [-Wempty-body]
rc=0
$ clang -c empty-body-loop.c -o c.o; echo rc=$?
empty-body-loop.c:4:14: warning: while loop has empty body [-Wempty-body]
empty-body-loop.c:9:15: warning: for loop has empty body [-Wempty-body]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `while (c);` + newline + deeper-indented statement, also after a blank line and in nested blocks; `for (; c;); g();` on one line.
Leaves correctly: `if (c);`, a following `{` block. Quiet in clang: the next statement at the loop's indentation.

Related: #4331 (closed) added -Wempty-body.

Suspected cause: The loop forms of clang's rule (a following statement that is on the loop's line or indented more than it) aren't tested; only `if` and a following block are.

## 33. [CONTRACT] -Wshift-count-overflow missed for a compound shift of a `char`/`short` lvalue by its width or more (below 32): `x <<= 8;`, `y >>= 16;`, `*p <<= 8;`

Repro `build/tapehunt/findings/expr/shift-count-narrow-compound.c`:

```c
void f(char x, short y, unsigned char *p)
{
    x <<= 8;
    y >>= 16;
    *p <<= 8;
    (void)x;
    (void)y;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c shift-count-narrow-compound.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c shift-count-narrow-compound.c -o n.o; echo rc=$?
shift-count-narrow-compound.c:3:7: warning: shift count >= width of type [-Wshift-count-overflow]
shift-count-narrow-compound.c:4:7: warning: shift count >= width of type [-Wshift-count-overflow]
shift-count-narrow-compound.c:5:8: warning: shift count >= width of type [-Wshift-count-overflow]
rc=0
$ clang -c shift-count-narrow-compound.c -o c.o; echo rc=$?
shift-count-narrow-compound.c:3:7: warning: shift count >= width of type [-Wshift-count-overflow]
shift-count-narrow-compound.c:4:7: warning: shift count >= width of type [-Wshift-count-overflow]
shift-count-narrow-compound.c:5:8: warning: shift count >= width of type [-Wshift-count-overflow]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept for `char`, `unsigned char`, `_Bool`, `short`, through `*p`, `p[1]`, globals, a struct member, a typedef, and counts written as a macro,
`sizeof(x) * 8` or `(4 + 4)`. A count of 32 or more leaves correctly; bit-field targets are quiet in clang.

Related: None found.

Suspected cause: The count is compared with the promoted type's width (32); clang compares a compound shift's count with the left operand's own type.

## 34. [CONTRACT] -Wtautological-compare (self-comparison) missed for `p->a == p->a`, `a[i] != a[i]` through a pointer, a global array's element, and identical enumerators (`E0 == E0`)

Repro `build/tapehunt/findings/expr/tautological-self-compare-member.c`:

```c
struct S { int a; };
enum E { E0, E1 };
int ga[4];
int f(struct S *p)
{
    return p->a == p->a;
}
int g(int *a, int i)
{
    return a[i] != a[i];
}
int h(void)
{
    return ga[0] == ga[0];
}
int k(void)
{
    return E0 == E0;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c tautological-self-compare-member.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c tautological-self-compare-member.c -o n.o; echo rc=$?
tautological-self-compare-member.c:6:17: warning: self-comparison always evaluates to true [-Wtautological-compare]
tautological-self-compare-member.c:10:17: warning: self-comparison always evaluates to false [-Wtautological-compare]
tautological-self-compare-member.c:14:18: warning: self-comparison always evaluates to true [-Wtautological-compare]
tautological-self-compare-member.c:18:15: warning: self-comparison always evaluates to true [-Wtautological-compare]
rc=0
$ clang -c tautological-self-compare-member.c -o c.o; echo rc=$?
tautological-self-compare-member.c:6:17: warning: self-comparison always evaluates to true [-Wtautological-compare]
tautological-self-compare-member.c:10:17: warning: self-comparison always evaluates to false [-Wtautological-compare]
tautological-self-compare-member.c:14:18: warning: self-comparison always evaluates to true [-Wtautological-compare]
tautological-self-compare-member.c:18:15: warning: self-comparison always evaluates to true [-Wtautological-compare]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `p->a OP p->a`, nested `p->a.b`, `p->a[1]`, a bit-field through a pointer, a volatile member, pointer subscripts, `ga[0] == ga[0]`,
`ga[x] == ga[x]`, `E0 == E0`, `E0 != E0`, `E1 <= E1`. Leaves correctly: plain names, a struct object's member (`s.a == s.a`), a local array's element.

Related: #4331 (closed) added the array -Wtautological-compare; docs/commands/tape.md:888 ("an object compared with itself").

Suspected cause: The same-object test handles names and direct members; places behind a pointer and enumerator constants aren't compared.

## 35. [CONTRACT] A `returns_nonnull` call compared with null (`r() == 0`: -Wtautological-pointer-compare) or used as a condition (`if (r())`: -Wpointer-bool-conversion) kept

Repro `build/tapehunt/findings/expr/returns-nonnull-compare.c`:

```c
int *r(void) __attribute__((returns_nonnull));
int f(void)
{
    return r() == 0;
}
int g(void)
{
    if (r())
    {
        return 1;
    }
    return 0;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c returns-nonnull-compare.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c returns-nonnull-compare.c -o n.o; echo rc=$?
returns-nonnull-compare.c:4:12: warning: comparison of nonnull function call 'r()' equal to a null pointer is 'false' on first encounter [-Wtautological-pointer-compare]
returns-nonnull-compare.c:8:9: warning: nonnull function call 'r()' will evaluate to 'true' on first encounter [-Wpointer-bool-conversion]
rc=0
$ clang -c returns-nonnull-compare.c -o c.o; echo rc=$?
returns-nonnull-compare.c:4:12: warning: comparison of nonnull function call 'r()' equal to a null pointer is 'false' on first encounter [-Wtautological-pointer-compare]
returns-nonnull-compare.c:8:9: warning: nonnull function call 'r()' will evaluate to 'true' on first encounter [-Wpointer-bool-conversion]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Related: #4344 (closed) is the nonnull-parameter comparison.

Suspected cause: The returns_nonnull attribute isn't looked at where a call's value is tested.

## 36. [CONTRACT] -Wreturn-stack-address missed for `return (long)&x;`, `return (int *)(long)&x;` and a returned VLA (`char b[n]; return b;`, `return &a[1];`)

Repro `build/tapehunt/findings/expr/return-stack-address.c`:

```c
long f(void)
{
    int x = 0;
    return (long)&x;
}
char *g(int n)
{
    char b[n];
    return b;
}
int *h(void)
{
    int x = 0;
    return (int *)(long)&x;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c return-stack-address.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c return-stack-address.c -o n.o; echo rc=$?
return-stack-address.c:4:19: warning: address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]
return-stack-address.c:9:12: warning: address of stack memory associated with local variable 'b' returned [-Wreturn-stack-address]
return-stack-address.c:14:26: warning: address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]
rc=0
$ clang -c return-stack-address.c -o c.o; echo rc=$?
return-stack-address.c:4:19: warning: address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]
return-stack-address.c:9:12: warning: address of stack memory associated with local variable 'b' returned [-Wreturn-stack-address]
return-stack-address.c:14:26: warning: address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `return &x;` and a fixed array leave correctly.

Related: #4331 (closed) added the warning; #4342 (closed) is the checker's `&a - &b`.

Suspected cause: The address is lost through the integer cast, and a VLA's address is a computed value rather than a frame slot's.

## 37. [CONTRACT] -Wsizeof-array-div missed: `sizeof(ga) / sizeof(short)` with `int ga[4]`, and with a VLA

Repro `build/tapehunt/findings/expr/sizeof-array-div.c`:

```c
int ga[4];
unsigned long f(void)
{
    return sizeof(ga) / sizeof(short);
}
unsigned long g(int x)
{
    int a[x];
    return sizeof(a) / sizeof(short);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c sizeof-array-div.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c sizeof-array-div.c -o n.o; echo rc=$?
sizeof-array-div.c:4:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short' [-Wsizeof-array-div]
sizeof-array-div.c:9:22: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short' [-Wsizeof-array-div]
rc=0
$ clang -c sizeof-array-div.c -o c.o; echo rc=$?
sizeof-array-div.c:4:23: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short' [-Wsizeof-array-div]
sizeof-array-div.c:9:22: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short' [-Wsizeof-array-div]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept with divisors `short`, `long`, `char`, `int *`, `sizeof(ga)`, `sizeof(&ga[0])`. `sizeof(ga) / sizeof(ga[0])` and `sizeof(int)` are quiet in clang.

Related: None found.

Suspected cause: No test of the divisor's type against the array's element type.

## 38. [CONTRACT] -Wsizeof-pointer-memaccess missed for `memset(s->p, 0, sizeof(s->p))`, `memset(&s, 0, sizeof(&s))`, `__builtin_memcpy(a, b, sizeof(a))`

Repro `build/tapehunt/findings/expr/sizeof-pointer-memaccess.c`:

```c
#include <string.h>
struct S { char *p; };
void f(struct S *s)
{
    memset(s->p, 0, sizeof(s->p));
}
void g(struct S s)
{
    memset(&s, 0, sizeof(&s));
}
void h(char *a, char *b)
{
    __builtin_memcpy(a, b, sizeof(a));
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c sizeof-pointer-memaccess.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c sizeof-pointer-memaccess.c -o n.o; echo rc=$?
sizeof-pointer-memaccess.c:5:29: warning: 'memset' call operates on objects of type 'char' while the size is based on a different type 'char *' [-Wsizeof-pointer-memaccess]
sizeof-pointer-memaccess.c:9:26: warning: 'memset' call operates on objects of type 'struct S' while the size is based on a different type 'struct S *' [-Wsizeof-pointer-memaccess]
sizeof-pointer-memaccess.c:13:35: warning: 'memcpy' call operates on objects of type 'char' while the size is based on a different type 'char *' [-Wsizeof-pointer-memaccess]
rc=0
$ clang -c sizeof-pointer-memaccess.c -o c.o; echo rc=$?
sizeof-pointer-memaccess.c:5:31: warning: 'memset' call operates on objects of type 'char' while the size is based on a different type 'char *' [-Wsizeof-pointer-memaccess]
sizeof-pointer-memaccess.c:9:26: warning: 'memset' call operates on objects of type 'struct S' while the size is based on a different type 'struct S *' [-Wsizeof-pointer-memaccess]
sizeof-pointer-memaccess.c:13:35: warning: '__builtin_memcpy' call operates on objects of type 'char' while the size is based on a different type 'char *' [-Wsizeof-pointer-memaccess]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Also kept: `__builtin_memset(a, 0, sizeof(a))`, `memset(*a, 0, sizeof(*a))` with `int **a`, `memset(&ga, 0, sizeof(&ga))`.
`memset(a, 0, sizeof(a))` with a pointer parameter through the library name leaves correctly.

Related: docs/commands/tape.md:1215-1225 lists -Wsizeof-pointer-memaccess among the library builtins' checks.

Suspected cause: The check matches a plain name in both places; member, address-of and dereference operands, and the `__builtin_` spellings, aren't matched.

## 39. [CONTRACT] -Wstring-plus-char missed: `const char *s; return s + 'a';`

Repro `build/tapehunt/findings/expr/string-plus-char.c`:

```c
const char *f(const char *s)
{
    return s + 'a';
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c string-plus-char.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c string-plus-char.c -o n.o; echo rc=$?
string-plus-char.c:3:14: warning: adding 'char' to a string pointer does not append to the string [-Wstring-plus-char]
rc=0
$ clang -c string-plus-char.c -o c.o; echo rc=$?
string-plus-char.c:3:14: warning: adding 'char' to a string pointer does not append to the string [-Wstring-plus-char]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Related: None found.

Suspected cause: No test for a character-literal addend on a char pointer.

## 40. [CONTRACT] -Wstring-compare missed for a wide literal: `s == L"abc"`

Repro `build/tapehunt/findings/expr/string-compare-wide.c`:

```c
int f(const int *s)
{
    return s == L"abc";
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c string-compare-wide.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c string-compare-wide.c -o n.o; echo rc=$?
string-compare-wide.c:3:14: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead) [-Wstring-compare]
rc=0
$ clang -c string-compare-wide.c -o c.o; echo rc=$?
string-compare-wide.c:3:14: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead) [-Wstring-compare]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: The narrow form (`s == "abc"`) leaves correctly.

Related: None found.

Suspected cause: The literal test is for narrow string literals only.

## 41. [CONTRACT] -Wabsolute-value missed for the complex functions: `cabs(double)`, `cabsf(double _Complex)` (also `cabsf(float)`)

Repro `build/tapehunt/findings/expr/absolute-value-complex.c`:

```c
#include <complex.h>
#include <math.h>
double f(double x)
{
    return cabs(x);
}
float g(double _Complex z)
{
    return cabsf(z);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c absolute-value-complex.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c absolute-value-complex.c -o n.o; echo rc=$?
absolute-value-complex.c:5:12: warning: using complex absolute value function 'cabs' when argument is of floating point type [-Wabsolute-value]
absolute-value-complex.c:9:12: warning: absolute value function 'cabsf' given an argument of type '_Complex double' but has parameter of type '_Complex float' which may cause truncation of value [-Wabsolute-value]
rc=0
$ clang -c absolute-value-complex.c -o c.o; echo rc=$?
absolute-value-complex.c:5:12: warning: using complex absolute value function 'cabs' when argument is of floating point type [-Wabsolute-value]
absolute-value-complex.c:9:12: warning: absolute value function 'cabsf' given an argument of type '_Complex double' but has parameter of type '_Complex float' which may cause truncation of value [-Wabsolute-value]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `abs(long)` and `fabs(int)` leave correctly.

Related: None found.

Suspected cause: The complex absolute-value functions aren't in the family the check knows.

## 42. [CONTRACT] -Wstring-plus-int missed for a wide literal: `L"abc" + x`

Repro `build/tapehunt/findings/expr/string-plus-int-wide.c`:

```c
const int *f(int x)
{
    return L"abc" + x;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c string-plus-int-wide.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c string-plus-int-wide.c -o n.o; echo rc=$?
string-plus-int-wide.c:3:19: warning: adding 'int' to a string does not append to the string [-Wstring-plus-int]
rc=0
$ clang -c string-plus-int-wide.c -o c.o; echo rc=$?
string-plus-int-wide.c:3:19: warning: adding 'int' to a string does not append to the string [-Wstring-plus-int]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `"abc" + x` leaves correctly.

Related: None found.

Suspected cause: As string-compare-wide.c.

## 43. [CONTRACT] After `#include <string.h>` (stdio.h, stdlib.h, errno.h, math.h, ctype.h, unistd.h...) the unit's first `&&`, `||` and `(` tokens are taken as written by a macro: -Wconstant-logical-operand and -Wparentheses-equality are lost

Repro `build/tapehunt/findings/expr/stale-operator-data-after-include.c`:

```c
#include <string.h>
int f(int x)
{
    return x && 5;
}
int g(int x)
{
    if ((x == 1))
    {
        return 1;
    }
    return 0;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c stale-operator-data-after-include.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c stale-operator-data-after-include.c -o n.o; echo rc=$?
stale-operator-data-after-include.c:4:14: warning: use of logical '&&' with constant operand [-Wconstant-logical-operand]
stale-operator-data-after-include.c:8:12: warning: equality comparison with extraneous parentheses [-Wparentheses-equality]
rc=0
$ clang -c stale-operator-data-after-include.c -o c.o; echo rc=$?
stale-operator-data-after-include.c:4:14: warning: use of logical '&&' with constant operand [-Wconstant-logical-operand]
stale-operator-data-after-include.c:8:12: warning: equality comparison with extraneous parentheses [-Wparentheses-equality]
rc=0
```

Repro `build/tapehunt/findings/expr/stale-operator-data-no-header.c`:

```c
#ifndef _BITS_TYPES_H
#if defined __x86_64__ && !defined __ILP32__
# define __WORDSIZE 64
#endif
#define __U32_TYPE unsigned int
#if __WORDSIZE == 32
#elif __WORDSIZE == 64
# define __UQUAD_TYPE unsigned long int
# define __STD_TYPE typedef
#endif
#ifndef _BITS_TYPESIZES_H
#if defined __x86_64__ && defined __ILP32__
#endif
#define __DEV_T_TYPE __UQUAD_TYPE
#define __UID_T_TYPE __U32_TYPE
#define __GID_T_TYPE __U32_TYPE
#ifdef __x86_64__
#endif
#endif
__STD_TYPE __DEV_T_TYPE __dev_t;
__STD_TYPE __UID_T_TYPE __uid_t;
__STD_TYPE __GID_T_TYPE __gid_t;
#endif
int f(int x) { return x && 5; }
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c stale-operator-data-no-header.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c stale-operator-data-no-header.c -o n.o; echo rc=$?
stale-operator-data-no-header.c:24:25: warning: use of logical '&&' with constant operand [-Wconstant-logical-operand]
rc=0
$ clang -c stale-operator-data-no-header.c -o c.o; echo rc=$?
stale-operator-data-no-header.c:24:25: warning: use of logical '&&' with constant operand [-Wconstant-logical-operand]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: `#include <string.h>` then `int f(int x) { return x && 5; }` is kept; without the include the unit leaves for -Wconstant-logical-operand.
The same for `if ((x == 1))` (-Wparentheses-equality). It depends on the token's position after the header, not on the header's meaning: with N
filler declarations `int qN;` between the include and the function, the unit is kept for N = 0..22, 24, 25, 34..37, ... after string.h, for almost
every N up to 44 after stdio.h and up to 60 after stdlib.h and unistd.h, for N = 0 only after errno.h, for none after stdint.h, and for none
with 200 fillers. stale-operator-data-no-header.c is the same without any system header (ddmin of bits/types.h, 23 lines of `#if`/`#define` and three
typedefs through macros): there exactly the tenth token after the preamble is affected (`&&` in `int f(int x) { return x && 5; }`, the second `(`
of `int f(int x) { if ((x == 1))`); one more declaration in between and the unit leaves.
Every unit that starts with a libc include and has such an operator in its first lines is affected.

Related: docs/commands/tape.md:1680-1684: "An operator a macro's body wrote is clang's quiet one: the front gives such an `&&` or `||` the data 1, as it does a parenthesis". No issue found.

Suspected cause: c_tape_expr.c:5654 reads the operator token's data (`*operator_data != 0` sets `BUSTER_TAPE_LOGICAL_MACRO`), and 5508 the parenthesis's; c_tape_front.c:5066 writes 1
for a macro body's `(`, `&&`, `||`. A text token's data slot is apparently not written for these punctuators, so it keeps what the slot held before
(the header's or the macros' tokens): a stale read of the window's data array.

## 44. [CONTRACT] -Wcompare-distinct-pointer-types missed when `int **` is compared with `const int **` as an `if`/`while` condition

Repro `build/tapehunt/findings/expr/compare-deep-const-condition.c`:

```c
int f(int **v, const int **w)
{
    if (w != v)
    {
        return 1;
    }
    return 0;
}
int g(char **v, const char **w)
{
    while (w < v)
    {
        w++;
    }
    return 0;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c compare-deep-const-condition.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c compare-deep-const-condition.c -o n.o; echo rc=$?
compare-deep-const-condition.c:3:11: warning: comparison of distinct pointer types ('const int **' and 'int **') [-Wcompare-distinct-pointer-types]
compare-deep-const-condition.c:11:14: warning: comparison of distinct pointer types ('const char **' and 'char **') [-Wcompare-distinct-pointer-types]
rc=0
$ clang -c compare-deep-const-condition.c -o c.o; echo rc=$?
compare-deep-const-condition.c:3:11: warning: comparison of distinct pointer types ('const int **' and 'int **') [-Wcompare-distinct-pointer-types]
compare-deep-const-condition.c:11:14: warning: comparison of distinct pointer types ('const char **' and 'char **') [-Wcompare-distinct-pointer-types]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: Kept: `if (w != v)`, `if (w == v)`, `if (w < v)`, `while (w != v)`, with `char **`/`const char **` and `int ***`/`const int ***`.
Leaves correctly: the same comparison as a value (`return w != v;`, `w == v ? 1 : 2`, `w != v && v`), `int *`/`float *`, `int **`/`float **`,
`int **`/`volatile int **`, `int **`/`unsigned **`. Quiet in clang: `int **` with `int *const *`.

Related: #4331 (closed) added -Wcompare-distinct-pointer-types.

Suspected cause: A comparison that is a condition takes another route than one whose value is used; that route compares the pointers' types without the deeper const.

## 45. [CONTRACT] -Wsizeof-pointer-memaccess and -Wsizeof-pointer-div missed when the pointer is a global: `memset(gp, 0, sizeof(gp))`, `sizeof(gp) / sizeof(gp[0])`

Repro `build/tapehunt/findings/expr/sizeof-pointer-global.c`:

```c
#include <string.h>
extern int *gp;
void f(void)
{
    memset(gp, 0, sizeof(gp));
}
unsigned long g(void)
{
    return sizeof(gp) / sizeof(gp[0]);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c sizeof-pointer-global.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c sizeof-pointer-global.c -o n.o; echo rc=$?
sizeof-pointer-global.c:5:26: warning: 'memset' call operates on objects of type 'int' while the size is based on a different type 'int *' [-Wsizeof-pointer-memaccess]
sizeof-pointer-global.c:9:23: warning: 'sizeof (gp)' will return the size of the pointer, not the array itself [-Wsizeof-pointer-div]
rc=0
$ clang -c sizeof-pointer-global.c -o c.o; echo rc=$?
sizeof-pointer-global.c:5:26: warning: 'memset' call operates on objects of type 'int' while the size is based on a different type 'int *' [-Wsizeof-pointer-memaccess]
sizeof-pointer-global.c:9:23: warning: 'sizeof (gp)' will return the size of the pointer, not the array itself [-Wsizeof-pointer-div]
rc=0
```

Expected: the tape path leaves the unit (the full pipeline's output above).

Boundary: The same with a parameter, a local or a static local pointer leaves correctly.

Related: None found.

Suspected cause: The checks look for a local object's name.

## 46. [CONTRACT (the full pipeline's error; clang warns)] `int s[1 ? 2 : n] = { 1 };` in a function: tape compiles it, `--no-tape` says `variable-sized object may not be initialized`, clang warns -Wgnu-folding-constant and compiles

Repro `build/tapehunt/findings/expr/folded-array-initialized.c`:

```c
extern int n;
int f(int x)
{
    int s[1 ? 2 : n] = { 1 };
    return s[0] + x;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c folded-array-initialized.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c folded-array-initialized.c -o n.o; echo rc=$?
folded-array-initialized.c:4:11: error: variable-sized object may not be initialized
rc=1
$ clang -c folded-array-initialized.c -o c.o; echo rc=$?
folded-array-initialized.c:4:9: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
rc=0
```

Expected: the two paths agree; clang's answer is the tape's here, but the unit is one the full pipeline doesn't compile silently.

Boundary: Three answers for one unit. Without the initializer all three are quiet (clang takes a VLA).

Related: None found.

Suspected cause: The same fold as gnu-folding-constant.c; the full pipeline takes the bound as a VLA where clang folds it.

## 47. [CONTRACT (the full pipeline's false positive; clang is quiet)] An enum whose underlying type is `long` (`enum EL { AL = 0x100000000L }`) passed to `%ld %lu %lx %zu`: `--no-tape` warns -Wformat, tape keeps, clang is quiet

Repro `build/tapehunt/findings/expr/fmt-enum-long.c`:

```c
int printf(const char *, ...);
enum EL { AL = 0x100000000L };
void f(enum EL a) { printf("%ld\n", a); }
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c fmt-enum-long.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c fmt-enum-long.c -o n.o; echo rc=$?
fmt-enum-long.c:3:37: warning: format specifies type 'long' but the argument has type 'enum EL' [-Wformat]
rc=0
$ clang -c fmt-enum-long.c -o c.o; echo rc=$?
(no diagnostics)
rc=0
```

Expected: the two paths agree; clang's answer is the tape's here, but the unit is one the full pipeline doesn't compile silently.

Boundary: Recorded as an inconsistency between the two paths; clang agrees with tape.

Related: None found.

Suspected cause: The full pipeline's format check takes every enum as int.

## 48. [INCONSISTENCY (the full pipeline's false error)] `_Generic(x, struct { int a; }: 1, default: 3)`: tape and clang compile it, `--no-tape` says `invalid or unsupported declaration`

Repro `build/tapehunt/findings/expr/generic-anonymous-struct-association.c`:

```c
int f(int x)
{
    return _Generic(x, struct { int a; }: 1, default: 3);
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c generic-anonymous-struct-association.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c generic-anonymous-struct-association.c -o n.o; echo rc=$?
generic-anonymous-struct-association.c:3:24: error: invalid or unsupported declaration
rc=1
$ clang -c generic-anonymous-struct-association.c -o c.o; echo rc=$?
(no diagnostics)
rc=0
```

Expected: the two paths agree; clang's answer is the tape's here, but the unit is one the full pipeline doesn't compile silently.

Related: None found.

Suspected cause: The full pipeline's `_Generic` association parser doesn't take a struct definition as a type name.

## 49. [CONTRACT (the full pipeline's false positives; clang is quiet)] After a call of a noreturn function the full pipeline still gives the run-time warnings (-Wunused-value, -Wconstant-conversion, -Wshift-count-overflow, -Wdivision-by-zero, -Warray-bounds...); tape keeps the unit, as clang's reachability does

Repro `build/tapehunt/findings/expr/after-noreturn-call.c`:

```c
void nr(void) __attribute__((noreturn));
extern int gi;
extern char gc;
void f(void)
{
    nr();
    gi + 1;
}
void g(void)
{
    __builtin_abort();
    gc = 300;
}
void h(void)
{
    nr();
    gi = gi << 40;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c after-noreturn-call.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c after-noreturn-call.c -o n.o; echo rc=$?
after-noreturn-call.c:7:8: warning: expression result unused [-Wunused-value]
after-noreturn-call.c:12:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]
after-noreturn-call.c:17:13: warning: shift count >= width of type [-Wshift-count-overflow]
rc=0
$ clang -c after-noreturn-call.c -o c.o; echo rc=$?
(no diagnostics)
rc=0
```

Expected: the two paths agree; clang's answer is the tape's here, but the unit is one the full pipeline doesn't compile silently.

Boundary: Seen for `__attribute__((noreturn))`, `_Noreturn`, `abort()`, `__builtin_abort()`, `__builtin_trap()`, both arms of an `if` ending in one, and a block
after one. In the dead-code matrix (14 contexts x 100 statements) 20 statements differ only in the two noreturn-call contexts. After
`return`, `break`, `goto`, `__builtin_unreachable()`, an endless loop, and under `if (0)` all three agree.

Related: None found.

Suspected cause: The full pipeline's reachability doesn't end a block at a noreturn call; the tape's does.

## 50. [CONTRACT (the full pipeline's false error; clang is quiet)] `_Bool x; x += p;` with a pointer `p`: tape and clang compile it, `--no-tape` says `invalid operands to binary expression`

Repro `build/tapehunt/findings/expr/bool-compound-add-pointer.c`:

```c
void f(int *v, _Bool x)
{
    x += v;
    (void)x;
}
```

```text
$ BUSTER_TEST_TAPE_BAILS=bails compiler-release -c bool-compound-add-pointer.c -o t.o; echo rc=$?
rc=0
(bails file: empty, the unit is kept; readelf -p .comment t.o: has "buster tape")
$ compiler-release --no-tape -c bool-compound-add-pointer.c -o n.o; echo rc=$?
bool-compound-add-pointer.c:3:7: error: invalid operands to binary expression ('_Bool' and 'int *')
rc=1
$ clang -c bool-compound-add-pointer.c -o c.o; echo rc=$?
(no diagnostics)
rc=0
```

Expected: the two paths agree; clang's answer is the tape's here, but the unit is one the full pipeline doesn't compile silently.

Boundary: Seen with a pointer, an array and a function as the right operand (the pointer matrix's `compound` context for `_Bool`).

Related: None found.

Suspected cause: The full pipeline types `x += p` as an assignment of the pointer sum to a `_Bool` without the conversion clang allows.

## Lower-priority notes (reproduced, recorded briefly)

`lvalue-assignment-result.c` is the lvalue entries' runnable form: `compiler-release -c` keeps it, `clang lv.o -o lv && ./lv`
exits with 223 = (1000 * (p == &x) + 100 * 7 + 10 * 5 + 9 + 10000 * x) mod 256 with x = 0: `(a = b) = 7` and `++a = 5` assign
the object, `({ y; }) = 9` assigns the parameter, and the static `int *p = &++x;` is `&x` with no increment.

BOTH-SILENT (tape keeps, `--no-tape` quiet, clang warns):
- formats: flag misuse (`%#d`, `%0s`, `%+s`, `%.n`, `%5n`), a `static const char F[] = "%d"` format object (`printf(F, 1L)`), `&"%d"[0]`,
  the whole scanf family (types, counts, invalid specifiers), `printf(0, v)` (-Wnonnull), a struct member's function pointer with a
  format or warn_unused_result attribute, `(&g)("%d", v)`, `format_arg` functions.
- -Wunused-comparison in a `for` init or increment (`for (;;c == 1) break;`); an unused compound literal `(int){1};`; unused `fma(c, c, c);`.
- `p == (char)0` (-Wpointer-compare), in every context of the dead-code matrix too.
- -Wconstant-conversion in dead code for values that fit the unsigned type (2147483648 to int, 32768 to short, 128/255 to signed char);
  `__builtin_popcount(0x100000000)`, `__builtin_clz(4294967296)`; `__builtin_expect(x, 1.5)`, `__atomic_load_n(p, 1.5)` (-Wliteral-conversion).
- `__atomic_load_n(p, 99)` and other bad orderings (-Watomic-memory-ordering, 9 shapes).
- `bzero(p, 0)` (-Wsuspicious-bzero); `memset(p, sizeof(struct S), 1)` (-Wmemset-transposed-args).
- `int *p = gs().arr;` (-Wdangling); `p < q` on function pointers (-Wordered-compare-function-pointers).
- `((int *)a)[4]` with `long a[2]` (-Warray-bounds); `l: return &&l;` (-Wreturn-stack-address).
- `switch (1) { case 2: ... }` ("no case matching constant switch condition").
- `malloc(sizeof(s))` for a `struct S *s` (-Walloc-size); `memset(s, 0, sizeof(struct S *))` (-Wsizeof-pointer-memaccess);
  `sizeof(p->p) / sizeof(p->p[0])` (-Wsizeof-pointer-div); `int a[2 ^ 3]` (-Wxor-used-as-pow); `strncat(d, s, sizeof(d))` (-Wstrncat-size).
- a typedef'd struct with warn_unused_result.

BOTH-ACCEPT (neither buster path refuses; clang errors): `int __builtin_abs(long);`, `int __builtin_strlen;`, `extern int __builtin_trap;`,
`int __builtin_bswap32;`.

The full pipeline differs from clang where tape left the unit (no contract break; inconsistencies of `--no-tape`):
- false positives: `%hn` with `char *` or `_Bool *`; `const char *const F = "hello"; printf(F);` (-Wformat-security); `printf(__func__, v)`;
  `_Atomic(float) x; x = 16777217`; -Winteger-overflow inside compound literals, conditional arms and atomics; `if (x == y) EMPTY;` with an
  empty macro; a typedef'd function type with warn_unused_result; `1 ? x : y;`.
- silent where clang warns: -Wdangling-else through `while`/`for`; a `_Generic`, `__builtin_choose_expr` or `__extension__` format;
  `va_arg(ap, int[2])` (-Wvarargs).
- `return (struct P){ &x };`: `--no-tape` warns -Wreturn-stack-address, clang doesn't, tape keeps.

clang 23.1.8 itself crashes (Trace/breakpoint trap) on `(void)va_arg(ap, int(void))` and on six probes of the pointer matrix; both buster paths give errors there.

## Covered with no contract break found

- printf family: every conversion x length modifier x argument type of the 3,800-probe matrix except the entries above (width/precision
  arguments, `%s`/`%p`/`%n` pointer kinds, `long` against `long long`, char/short promotions, floating types, argument counts, positional
  arguments and scanf sets leave).
- -Wconstant-conversion, -Wbitfield-constant-conversion, -Winteger-overflow, shift counts on int and wider, division by zero, int to pointer
  and pointer to int, across 66 contexts (6,600 probes), apart from the dead-arm and non-literal-null entries.
- pointer conversions: 121 type pairs x 36 contexts (4,356 probes): qualifier drops, distinct pointees, int/pointer, function pointer
  mismatches, `void *` against function pointers, arrays, records, enums; only the noreturn, record-cast, conditional and deep-const
  entries above.
- lvalue and const rules other than the lvalue entries (const objects, members, elements, arrays, functions, casts, bit-field addresses,
  register variables); operator constraints (304 probes: operand types of every operator, `void` values, incomplete types in arithmetic).
- statements: break/continue/case/default placement, duplicate cases after conversion, jumps into VLA and statement-expression
  scopes, labels (duplicate, undefined, unused), return in every control shape (-Wreturn-type), -Wswitch and enum coverage, dangling else,
  -Wparentheses, -Wlogical-not-parentheses, -Wint-in-bool-context, -Wtautological comparisons of unsigned and
  out-of-range constants, array and function addresses against null, -Wunsequenced, -Warray-bounds (107 probes), -Wxor-used-as-pow,
  -Wenum-compare and enum conversion, deprecated/unavailable, nonnull arguments, null dereference.
- builtins: argument counts and types (410 probes), `__builtin_X` of 339 library names with matching arguments.
- `_Generic`, statement expressions, compound literals, `sizeof`/`_Alignof` on bad operands, comma in constant expressions, VLAs (388 probes),
  apart from the entries above.
- 14 dead-code contexts x 100 diagnostics (1,400 probes): apart from the unused-result, noreturn and known entries, a diagnostic the path
  gives in live code it also gives (or clang also drops) after `return`, `break`, `continue`, `goto`, under `if (0)`, in a `switch` before its
  first `case`, after `__builtin_unreachable()` and after an endless loop.

## Leads not finished

- stale-operator-data: only `&&`, `||` and `(` were tried. Whether another token kind's data is read the same way (and decides more than
  a warning) was not looked at; the positions affected were mapped for eight headers with one filler shape only.
- lvalue entries: not tried with `_Atomic`, vector, `__int128`, complex and `long double` operands, nor what code `&({ struct S s; s; })` gets.
- cast-between-structs: what the object does for records of different sizes was not run.
- format: `%hhn`/`%hn`/`%ln` pointee matrix beyond the known const case; `wprintf`; `strftime`/`strfmon` formats; `os_log`.
- -Wfortify-source and `__builtin_expect`'s pointer operand were skipped as told (#4293, #4507, #4379).
- no GitHub issue was opened or commented; related issue numbers come from `gh api search/issues` title searches only.
