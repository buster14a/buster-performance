# Area `decl`: declarations the tape path keeps although the full pipeline (and clang) refuse or warn

Compiler: `build/tapehunt/compiler-release`; clang 23.1.8. Every repro below is its own unit under
`build/tapehunt/findings/decl/`. "kept" means: exit 0, empty stderr, `BUSTER_TEST_TAPE_BAILS` file empty and
`.comment` holds `buster tape`. Transcripts were produced by `decl/rec.sh NAME [flags]`, which runs exactly the
three commands shown (diagnostic lines only; carets dropped). Where a repro file holds several lines, every line
was also probed as its own unit (batches `decl/b*.txt`, `decl/k23.txt`, `decl/kw.txt`) and kept alone.

Issue search (read-only `gh api search/issues`): #4330, #4332, #4343, #4351 (all closed) are earlier batteries of the
same kind; none of the shapes below is in their tables. #4245 (open) is about attributes the path *leaves* at.
#4591 (open) covers C23 `u8` strings (see D2). docs/commands/tape.md:2055-2059 documents the block-scope
redefinition check as "Narrower: ... a static's, an extern's or an overaligned local's name again" (see B2).

# A. Syntax errors in declarations kept (CONTRACT)

## A1. [CONTRACT] A parameter list without the comma between two parameters

Repro: `findings/decl/param-missing-comma.c`

```c
int f(int a int b) { return a + b; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/param-missing-comma.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/param-missing-comma.c -o n.o; echo rc=$?
findings/decl/param-missing-comma.c:1:13: error: expected ')'
1 error generated.
rc=1
$ clang -c findings/decl/param-missing-comma.c -o c.o; echo rc=$?
findings/decl/param-missing-comma.c:1:13: error: expected ')'
findings/decl/param-missing-comma.c:1:33: error: use of undeclared identifier 'b'
2 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected ')'`.
Boundary: appears whenever the token after a complete parameter starts a type (`int *a int *b`, `struct S a struct S b`,
`T a T b`, `int a[2] int b[2]`), in a prototype, a definition (the body then uses both: `f(1, 2)` returns 12 for
`x * 10 + y`), a function pointer (file scope, local, member, parameter), a typedef and a cast's type name.
More kept forms (`decl/b11.txt`): `int f(int a, int b int c)`, `int f(int a const int b)`, `int f(int a register int b)`,
`int f(void *p void *q)`, `int f(int g(void) int h(void))`, `int f(int (*)(void) int (*)(void))`, `typedef int T; int f(T T T);`,
`int f(int a __attribute__((unused)) int b)`; a later compatible redeclaration `int f(int, int);` is accepted with it.
Vanishes when the stray token is not a type start (`int f(int a b)`, `int f(int a 5)`, `int f(int a ...)` all leave).
Suspected cause: `c_tape_types.c:4778-4822`, the parameter loop of the declarator: after a staged parameter the next
token is dispatched again (`,`, `...`, or "a type starts another parameter") without requiring `,` or `)`.

## A2. [CONTRACT] `...` that is not the parameter list's last

Repro: `findings/decl/param-ellipsis-not-last.c`

```c
int f(int a, ..., int b) { return a + b; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/param-ellipsis-not-last.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/param-ellipsis-not-last.c -o n.o; echo rc=$?
findings/decl/param-ellipsis-not-last.c:1:17: error: expected ')'
1 error generated.
rc=1
$ clang -c findings/decl/param-ellipsis-not-last.c -o c.o; echo rc=$?
findings/decl/param-ellipsis-not-last.c:1:17: error: expected ')'
findings/decl/param-ellipsis-not-last.c:1:39: error: use of undeclared identifier 'b'
2 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected ')'`.
Siblings kept: `int f(int a, ..., ...);`, `int (*f)(int a, ..., int b);`, `typedef int F(int a, ..., int b);`,
`int f(int (*g)(int a, ..., int b));`, and a call through it (`f(1, 2)`). The definition's `b` is usable in the body.
`int f(int a, ... int b);` (no comma after the ellipsis either) is kept too. `int f(int a, ... b)`, `int f(int a, ...,)`
and `int f(int a, ... ...)` leave.
Suspected cause: `c_tape_types.c:4788-4799`: the `TAPE_ELLIPSIS` arm sets `f->variadic` and advances; nothing
requires `)` next.

## A3. [CONTRACT] `[static]` without a size, `[static static 3]`, `[static *]` in a parameter's array

Repro: `findings/decl/param-array-static-no-size.c`

```c
int f(int a[static]) { return a[0]; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/param-array-static-no-size.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/param-array-static-no-size.c -o n.o; echo rc=$?
findings/decl/param-array-static-no-size.c:1:5: error: invalid or unsupported declaration
1 error generated.
rc=1
$ clang -c findings/decl/param-array-static-no-size.c -o c.o; echo rc=$?
findings/decl/param-array-static-no-size.c:1:13: error: 'static' may not be used without an array size
1 error generated.
rc=1
```

Expected: leave; clang: `'static' may not be used without an array size` (`--no-tape`: "invalid or unsupported
declaration").
Siblings kept: `int f(int [static]);`, `int f(int a[static static 3]);`, `int f(int a[static const static 3]);`,
`int f(int a[static *]);` (clang: "'static' may not be used with an unspecified variable length array size"),
`typedef int F(int a[static]);`, `int f(int (*g)(int a[static]));`, a local `int (*g)(int a[static]);`.
`int a[static 3];` (not a parameter), `int f(int a[2][static 3])`, `int f(int a[3 static])`, `[static 0]`, `[static -1]`
leave.

## A4. [CONTRACT] Member declarators without a name (`int a, ;`, `int , b;`, `int *;`, `int [3];`, `int (*)(void);`)

Repro: `findings/decl/member-empty-declarator.c`

```c
struct S { int a, ; int , b; int *; int [3]; int (*)(void); };
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/member-empty-declarator.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/member-empty-declarator.c -o n.o; echo rc=$?
findings/decl/member-empty-declarator.c:1:19: error: expected member name or ';' after declaration specifiers
1 error generated.
rc=1
$ clang -c findings/decl/member-empty-declarator.c -o c.o; echo rc=$?
findings/decl/member-empty-declarator.c:1:19: error: expected member name or ';' after declaration specifiers
findings/decl/member-empty-declarator.c:1:25: error: expected member name or ';' after declaration specifiers
findings/decl/member-empty-declarator.c:1:35: error: expected member name or ';' after declaration specifiers
findings/decl/member-empty-declarator.c:1:41: error: expected member name or ';' after declaration specifiers
findings/decl/member-empty-declarator.c:1:52: error: expected member name or ';' after declaration specifiers
5 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected member name or ';' after declaration specifiers`.
The path lays an unnamed member out for each empty declarator: `struct S { int a, ; int , b; int *; int c; }` has
`sizeof` 32 on the tape path (a, an unnamed int, an unnamed int, b, an unnamed pointer, c).
Siblings kept (each alone): `struct S { int a, ; };`, `{ int a,, b; }`, `{ int , a; }`, `{ int , ; }`, `{ int ,,, ; }`,
`{ int a : 3, ; }`, `{ int , : 3; }`, `{ int *a, , *b; }`, `{ int *, a; }`, `{ struct { int a; } , b; }`, in a union and
in a block-scope struct. `struct S { int; }` and `struct S { int (); }` leave.
Suspected cause: `c_tape_types.c:6831-6850`: the member-declarator loop calls `tape_cc_declarator` unless the next
token is `:` or `;`, and a declarator without a name is accepted (`declarator.name == 0` is only refused for packed
members, line 6892).

## A5. [CONTRACT] A member without a type specifier (`const a;`, implicit int)

Repro: `findings/decl/member-implicit-int.c`

```c
struct S { const a; };
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/member-implicit-int.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/member-implicit-int.c -o n.o; echo rc=$?
findings/decl/member-implicit-int.c:1:18: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]
1 error generated.
rc=1
$ clang -c findings/decl/member-implicit-int.c -o c.o; echo rc=$?
findings/decl/member-implicit-int.c:1:18: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]
1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: error `type specifier missing, defaults to 'int'` (C99 and later; with
`-std=c23`: "a type specifier is required for all declarations"). Kept under `-std=c99`, `c11`, `c17`, `c23`, `gnu23`
and the default. File scope (`const x = 1;`), locals, parameters and `typedef T;` leave: only members are missed.
(`-std=c89` is quiet in all three compilers.)

## A6. [MISCOMPILE + CONTRACT] A member declaration that is only a typedef's name (`T;`) becomes an anonymous member: layout differs from clang's, warning lost

Repro: `findings/decl/member-typedef-name-only.c` (with or without `-w`)

```c
#include <stdio.h>
typedef struct { int a; } T;
struct S { T; char c; };
int main(void) { printf("%d\n", (int)sizeof(struct S)); return 0; }
```

```
$ ./compiler-release -c  findings/decl/member-typedef-name-only.c -o t.o; echo rc=$?; readelf -p .comment t.o | grep -o 'buster tape'; clang t.o -o t.exe && ./t.exe
rc=0
buster tape
8
$ ./compiler-release -c --no-tape  findings/decl/member-typedef-name-only.c -o n.o; echo rc=$?; clang n.o -o n.exe && ./n.exe
findings/decl/member-typedef-name-only.c:3:12: warning: declaration does not declare anything [-Wmissing-declarations]
1 warning generated.
rc=0
1
$ clang -O0  findings/decl/member-typedef-name-only.c -o c0.exe && ./c0.exe; clang -O2  findings/decl/member-typedef-name-only.c -o c2.exe && ./c2.exe
findings/decl/member-typedef-name-only.c:3:12: warning: declaration does not declare anything [-Wmissing-declarations]
1 warning generated.
1
findings/decl/member-typedef-name-only.c:3:12: warning: declaration does not declare anything [-Wmissing-declarations]
1 warning generated.
1
$ ./compiler-release -c -w findings/decl/member-typedef-name-only.c -o t.o; echo rc=$?; readelf -p .comment t.o | grep -o 'buster tape'; clang t.o -o t.exe && ./t.exe
rc=0
buster tape
8
$ ./compiler-release -c --no-tape -w findings/decl/member-typedef-name-only.c -o n.o; echo rc=$?; clang n.o -o n.exe && ./n.exe
rc=0
1
$ clang -O0 -w findings/decl/member-typedef-name-only.c -o c0.exe && ./c0.exe; clang -O2 -w findings/decl/member-typedef-name-only.c -o c2.exe && ./c2.exe
1
1
```

Expected: `sizeof(struct S)` is 1 as with clang -O0, clang -O2 and `--no-tape` (clang ignores a declaration that
is only a typedef's name unless `-fms-extensions`; it warns `-Wmissing-declarations`, which `-w` silences, so with
`-w` the unit is one all three accept silently and the tape object alone differs: 8). Without `-w` it is also a
CONTRACT case (the warning is lost).
The path also resolves the typedef's members through `S`: `int f(struct S *s) { return s->a; }` is kept (clang and
`--no-tape`: no member named 'a').
Siblings kept, each warning in `--no-tape`/clang (`decl/b11.txt`): a typedef of an untagged union
(`findings/decl/member-typedef-name-only-union.c`: sizeof 16 on the tape path, 1 with clang), `const T;`, `volatile T;`, a typedef of the
typedef (`typedef T U; struct S { U; }`), `__typeof__(T);`, inside a union, inside a nested struct. A typedef of a
*tagged* struct (`typedef struct Q { int a; } T; struct S { T; }`) and `_Atomic(T);` leave.
Boundary: `struct S { struct { int a; }; char c; }` (a record defined in place) is a real anonymous member in all
three; `struct S { struct T; int b; }` and `struct S { int; int a; }` leave.
Suspected cause: `c_tape_types.c:6815-6829`: a member declaration without a declarator is taken as an anonymous
member whenever its type is an untagged record (`types[...].tag == 0`), which is also true of a typedef's name for
an untagged struct; clang asks for a record *defined* in that declaration.

## A7. [CONTRACT] A function definition after a comma in a declaration (`int x, f(void) { ... }`)

Repro: `findings/decl/function-definition-after-comma.c`

```c
int x, f(void) { return 3; }
int g(void) { return f() + x; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/function-definition-after-comma.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/function-definition-after-comma.c -o n.o; echo rc=$?
findings/decl/function-definition-after-comma.c:1:15: error: expected ';' after top level declarator
1 error generated.
rc=1
$ clang -c findings/decl/function-definition-after-comma.c -o c.o; echo rc=$?
findings/decl/function-definition-after-comma.c:1:15: error: expected ';' after top level declarator
1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected ';' after top level declarator`.
The path defines both `x` and `f` (a program calling `f() + x` links and prints 3).
Siblings kept: `int *p, f(void) {...}`, `int x = 1, f(void) {...}`, `int g(void), f(void) {...}`, `int a[2], f(void) {...}`,
`int a, b, f(void) {...}`, `static int x, f(void) {...}`, `struct S { int a; } s, f(void) { return s; }`.
`typedef int T, f(void) {...}`, a K&R definition after a comma and `int f(void) {...}, x;` leave.

## A8. [CONTRACT] Sibling of the known `struct S {...} struct T {...} x;`: any two tag specifiers run together

Repro: `findings/decl/tags-run-together-siblings.c`

```c
enum E { A } struct S { int a; } x;
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/tags-run-together-siblings.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/tags-run-together-siblings.c -o n.o; echo rc=$?
findings/decl/tags-run-together-siblings.c:1:13: error: expected ';' after enum
1 error generated.
rc=1
$ clang -c findings/decl/tags-run-together-siblings.c -o c.o; echo rc=$?
findings/decl/tags-run-together-siblings.c:1:13: error: expected ';' after enum
1 error generated.
rc=1
```

Same bug as the README's known one (not new): it also holds for `enum E { A } struct S { int a; } x;`,
`struct S { int a; } enum E { A } x;`, `union S { int a; } union T { int b; } x;` and under `typedef`.
`struct S { int a; } int x;` and `int struct S { int a; } x;` leave ("type specifiers that don't combine").

## A9. [CONTRACT] `_Alignas` between `struct` and its tag

Repro: `findings/decl/alignas-between-struct-and-tag.c`

```c
struct _Alignas(8) S { int a; };
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/alignas-between-struct-and-tag.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/alignas-between-struct-and-tag.c -o n.o; echo rc=$?
findings/decl/alignas-between-struct-and-tag.c:1:1: error: declaration of anonymous struct must be a definition
1 error generated.
rc=1
$ clang -c findings/decl/alignas-between-struct-and-tag.c -o c.o; echo rc=$?
findings/decl/alignas-between-struct-and-tag.c:1:1: error: declaration of anonymous struct must be a definition
findings/decl/alignas-between-struct-and-tag.c:1:1: warning: declaration does not declare anything [-Wmissing-declarations]
1 warning and 1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `declaration of anonymous struct must be a definition`.

## A10. [CONTRACT] A declaration as the body of if/else/while/do/for/switch

Repro: `findings/decl/declaration-as-substatement.c`

```c
#include <stdio.h>
int main(void) { int x = 5; if (x) int x = 7; printf("%d\n", x); return 0; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/declaration-as-substatement.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/declaration-as-substatement.c -o n.o; echo rc=$?
findings/decl/declaration-as-substatement.c:2:36: error: expected expression
1 error generated.
rc=1
$ clang -c findings/decl/declaration-as-substatement.c -o c.o; echo rc=$?
findings/decl/declaration-as-substatement.c:2:36: error: expected expression
1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected expression`.
The declaration lands in the *enclosing* block: the repro prints 7 on the tape path (the inner `int x` silently
redefines the block's `x`; clang refuses the unit).
Siblings kept: every declaration start probed after `if (c)`: `int x;`, `int a[2];`, `char *p = 0;`, `unsigned`,
`double`, `_Bool`, `const`/`volatile`/`register`/`static`/`extern`/`typedef`, a typedef's name, `struct S {...} s;`,
`struct S {...};`, `enum {A} e;`, `__typeof__(c) x`, `__auto_type`, `__extension__ int`, `__attribute__((unused)) int`,
`_Static_assert(1, "");`, `int g(void);`; and the bodies of `else`, `else if`, `while`, `do`, `for` and `switch (c) int x = 1;`.
(A declaration after a `case`/`default`/ordinary label is the known C23-extension warning, both paths silent.)

## A11. [CONTRACT] Initializer lists with missing or extra commas

Repro: `findings/decl/initializer-list-separators.c`

```c
#include <stdio.h>
int a[3] = { 1 2 };
int b[3] = { 1,, 2 };
int c[3] = { , 7 };
int d[2][2] = { { 1 } { 2 } };
struct S { int a, b; } s = { , };
int main(void) { printf("%d %d %d | %d %d %d | %d %d %d\n", a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]); return 0; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/initializer-list-separators.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/initializer-list-separators.c -o n.o; echo rc=$?
findings/decl/initializer-list-separators.c:2:16: error: expected '}'
findings/decl/initializer-list-separators.c:3:16: error: expected expression
findings/decl/initializer-list-separators.c:4:14: error: expected expression
findings/decl/initializer-list-separators.c:5:23: error: expected '}'
findings/decl/initializer-list-separators.c:6:30: error: expected expression
5 errors generated.
rc=1
$ clang -c findings/decl/initializer-list-separators.c -o c.o; echo rc=$?
findings/decl/initializer-list-separators.c:2:16: error: expected '}'
findings/decl/initializer-list-separators.c:3:16: error: expected expression
findings/decl/initializer-list-separators.c:4:14: error: expected expression
findings/decl/initializer-list-separators.c:5:23: error: expected '}'
findings/decl/initializer-list-separators.c:6:30: error: expected expression
5 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected '}'` / `expected expression`.
The tape object's data: `{ 1 2 }` = 1,2,0; `{ 1,, 2 }` = 1,2,0; `{ , 7 }` = 7,0,0 (program output above the errors).
Kept at file scope and for automatic arrays, for structs (`{ 1,, 2 }`, `{ , 1 }`, `{ , }`, `{ 1 2 }`), and nested
(`{ { 1,, 2 } }`, `{ { , 1 } }`, `{ { 1 } { 2 } }`, `{ { 1 } 2 }`). `{ 1; 2 }`, `{ 1 } 2;`, an unclosed or doubly closed
list leave.

## A12. [CONTRACT] An attribute list without a comma between attributes

Repro: `findings/decl/attribute-list-missing-comma.c`

```c
int x __attribute__((unused used));
int f(void) __attribute__((noinline cold));
struct S { int a; } __attribute__((packed aligned(8)));
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-list-missing-comma.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-list-missing-comma.c -o n.o; echo rc=$?
findings/decl/attribute-list-missing-comma.c:1:28: error: expected ')'
findings/decl/attribute-list-missing-comma.c:2:36: error: expected ')'
findings/decl/attribute-list-missing-comma.c:3:42: error: expected ')'
3 errors generated.
rc=1
$ clang -c findings/decl/attribute-list-missing-comma.c -o c.o; echo rc=$?
findings/decl/attribute-list-missing-comma.c:1:28: error: expected ')'
findings/decl/attribute-list-missing-comma.c:2:36: error: expected ')'
findings/decl/attribute-list-missing-comma.c:3:42: error: expected ')'
3 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected ')'`. Kept on an object, a function, a member, a parameter
(`int a __attribute__((unused noescape))`), a struct, an enum (`packed unused`); a typedef's and a local's leave.

## A13. [CONTRACT] asm labels where clang takes none: a parameter, a member, two on one declarator

Repro: `findings/decl/asm-label-on-parameter-or-member.c`

```c
void f(int x __asm__("a"));
struct S { int m __asm__("b"); };
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/asm-label-on-parameter-or-member.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/asm-label-on-parameter-or-member.c -o n.o; echo rc=$?
findings/decl/asm-label-on-parameter-or-member.c:1:14: error: expected ')'
findings/decl/asm-label-on-parameter-or-member.c:2:17: error: expected ';' at end of declaration list
2 errors generated.
rc=1
$ clang -c findings/decl/asm-label-on-parameter-or-member.c -o c.o; echo rc=$?
findings/decl/asm-label-on-parameter-or-member.c:1:14: error: expected ')'
findings/decl/asm-label-on-parameter-or-member.c:2:17: error: expected ';' at end of declaration list
2 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected ')'` (parameter), `expected ';' at end of declaration list` (member).
Also kept: `void f(int x __asm__("a")) { }` (a definition), `void f(void (*g)(int x __asm__("a")));`, and two labels on
one declarator, `findings/decl/asm-label-twice.c`:

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/asm-label-twice.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/asm-label-twice.c -o n.o; echo rc=$?
findings/decl/asm-label-twice.c:1:5: error: conflicting asm label
1 error generated.
rc=1
$ clang -c findings/decl/asm-label-twice.c -o c.o; echo rc=$?
findings/decl/asm-label-twice.c:1:19: error: expected ';' after top level declarator
1 error generated.
rc=1
```

# B. Redeclarations and name clashes kept (CONTRACT)

## B1. [CONTRACT] A block-scope typedef redefined with another type

Repro: `findings/decl/block-typedef-redefinition.c`

```c
void f(void) { typedef int T; typedef long T; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/block-typedef-redefinition.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/block-typedef-redefinition.c -o n.o; echo rc=$?
findings/decl/block-typedef-redefinition.c:1:44: error: typedef redefinition with different types ('long' vs 'int')
1 error generated.
rc=1
$ clang -c findings/decl/block-typedef-redefinition.c -o c.o; echo rc=$?
findings/decl/block-typedef-redefinition.c:1:44: error: typedef redefinition with different types ('long' vs 'int')
1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `typedef redefinition with different types ('long' vs 'int')`.
The file-scope form (`typedef int T; typedef long T;`) leaves; in a block every probed difference is kept: pointer,
array size, function type, qualifier, signedness, two untagged structs, a variably modified type
(`typedef int T[n]; typedef int T[n];`), in a nested block and in a loop body.

## B2. [CONTRACT] Block-scope names declared again as another kind (typedef/enumerator/object/parameter)

Repro: `findings/decl/block-redefinition-other-kind.c`

```c
int f(int p)
{
    typedef int T; int T = 1;
    enum { A }; int A = 2;
    int v; typedef int v;
    static int s; static long s;
    enum { p };
    return T + A;
}
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/block-redefinition-other-kind.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/block-redefinition-other-kind.c -o n.o; echo rc=$?
findings/decl/block-redefinition-other-kind.c:3:24: error: redefinition of 'T' as different kind of symbol
findings/decl/block-redefinition-other-kind.c:4:21: error: redefinition of 'A' as different kind of symbol
findings/decl/block-redefinition-other-kind.c:5:24: error: redefinition of 'v' as different kind of symbol
findings/decl/block-redefinition-other-kind.c:6:31: error: redefinition of 's' with a different type: 'long' vs 'int'
findings/decl/block-redefinition-other-kind.c:7:12: error: redefinition of 'p'
findings/decl/block-redefinition-other-kind.c:8:12: error: invalid or unsupported declaration
6 errors generated.
rc=1
$ clang -c findings/decl/block-redefinition-other-kind.c -o c.o; echo rc=$?
findings/decl/block-redefinition-other-kind.c:3:24: error: redefinition of 'T' as different kind of symbol
findings/decl/block-redefinition-other-kind.c:4:21: error: redefinition of 'A' as different kind of symbol
findings/decl/block-redefinition-other-kind.c:5:24: error: redefinition of 'v' as different kind of symbol
findings/decl/block-redefinition-other-kind.c:6:31: error: redefinition of 's' with a different type: 'long' vs 'int'
findings/decl/block-redefinition-other-kind.c:7:12: error: redefinition of 'p'
findings/decl/block-redefinition-other-kind.c:8:12: error: unexpected type name 'T': expected expression
6 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `redefinition of 'T' as different kind of symbol`, `redefinition of 'A'`, ...
The file-scope forms were fixed by #4332 (`tape_cc_kind_changes`); block scope is not covered. Kept alone:
`typedef int T; int T;` (both orders, with or without an initializer), `enum { A }; int A;` (both orders),
`enum { A }; enum { A };`, `enum { A, A };`, `enum { A }; typedef int A;` (both orders), `int A(void); enum { A };`,
a parameter redeclared by `typedef int x;`, `enum { x };` or `static int x;`, `static int x; typedef int x;`,
`({ int x = 1; int x = 2; x; })` inside a statement expression.
tape.md:2055-2059 documents `tape_cc_local_again` (`c_tape_cc.c:5781`) as covering automatic objects only and says
"Narrower: ... a static's, an extern's or an overaligned local's name again": so the static forms below are a
*documented* gap, the typedef/enumerator ones are not mentioned. Repro `findings/decl/block-static-redefinition.c`
(also `static int x; static long x;`, `static int x = 1; static int x = 2;`, `int x; static int x;`, `static int x; int x;`):

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/block-static-redefinition.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/block-static-redefinition.c -o n.o; echo rc=$?
findings/decl/block-static-redefinition.c:1:41: error: redefinition of 'x'
1 error generated.
rc=1
$ clang -c findings/decl/block-static-redefinition.c -o c.o; echo rc=$?
findings/decl/block-static-redefinition.c:1:41: error: redefinition of 'x'
1 error generated.
rc=1
```

## B3. [CONTRACT] `struct S;` in a block does not hide the outer `struct S`

Repro: `findings/decl/block-tag-forward-declaration-no-shadow.c`

```c
struct S { int a; }; int f(void) { struct S; struct S *p = 0; return p->a; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/block-tag-forward-declaration-no-shadow.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/block-tag-forward-declaration-no-shadow.c -o n.o; echo rc=$?
findings/decl/block-tag-forward-declaration-no-shadow.c:1:71: error: incomplete type is not permitted here
1 error generated.
rc=1
$ clang -c findings/decl/block-tag-forward-declaration-no-shadow.c -o c.o; echo rc=$?
findings/decl/block-tag-forward-declaration-no-shadow.c:1:71: error: incomplete definition of type 'struct S'
1 error generated.
rc=1
```

Expected: leave; `--no-tape`: `incomplete type is not permitted here`, clang: `incomplete definition of type 'struct S'`
(C11 6.7.2.3p7: the block's `struct S;` declares a new, incomplete type). The path reads `p->a` of the file-scope
struct.

## B4. [CONTRACT] Conflicting asm labels on redeclarations

Repro: `findings/decl/asm-label-conflict.c`

```c
int x __asm__("a"); int x __asm__("b");
int f(void) __asm__("c"); int f(void) __asm__("d");
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/asm-label-conflict.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/asm-label-conflict.c -o n.o; echo rc=$?
findings/decl/asm-label-conflict.c:1:25: error: conflicting asm label
findings/decl/asm-label-conflict.c:2:31: error: conflicting asm label
2 errors generated.
rc=1
$ clang -c findings/decl/asm-label-conflict.c -o c.o; echo rc=$?
findings/decl/asm-label-conflict.c:1:25: error: conflicting asm label
findings/decl/asm-label-conflict.c:2:31: error: conflicting asm label
2 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `conflicting asm label`. Also kept: a block's `extern int x __asm__("b");` after a
file-scope `int x __asm__("a");`. The same label twice is fine in all three.
Sibling, a label added after the first use (`findings/decl/asm-label-after-use.c`; also for a function after a call):

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/asm-label-after-use.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/asm-label-after-use.c -o n.o; echo rc=$?
findings/decl/asm-label-after-use.c:1:45: error: invalid or unsupported declaration
1 error generated.
rc=1
$ clang -c findings/decl/asm-label-after-use.c -o c.o; echo rc=$?
findings/decl/asm-label-after-use.c:1:45: error: cannot apply asm label to variable after its first use
1 error generated.
rc=1
```

# C. Constant expressions and types in declarations (CONTRACT)

## C1. [CONTRACT] A pointer-typed constant where an integer constant expression is required

Repro: `findings/decl/pointer-typed-constant-expression.c`

```c
int a[(char*)1];
enum E { A = (char*)0, B = 1 ? 2 : (char*)0 };
struct S { int w : (char*)3; };
_Alignas((char*)8) int x;
int f(int p[static (char*)1]);
int d[2] = { [(char*)1] = 1 };
typedef int V __attribute__((vector_size((char*)16)));
int y __attribute__((aligned((char*)8)));
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/pointer-typed-constant-expression.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/pointer-typed-constant-expression.c -o n.o; echo rc=$?
findings/decl/pointer-typed-constant-expression.c:1:7: error: size of array has non-integer type 'char *'
findings/decl/pointer-typed-constant-expression.c:2:14: error: integer constant expression must have integer type, not 'char *'
findings/decl/pointer-typed-constant-expression.c:2:28: error: integer constant expression must have integer type, not 'char *'
findings/decl/pointer-typed-constant-expression.c:3:16: error: invalid or unsupported declaration
4 errors generated.
rc=1
$ clang -c findings/decl/pointer-typed-constant-expression.c -o c.o; echo rc=$?
findings/decl/pointer-typed-constant-expression.c:1:7: error: size of array has non-integer type 'char *'
findings/decl/pointer-typed-constant-expression.c:2:14: error: integer constant expression must have integer type, not 'char *'
findings/decl/pointer-typed-constant-expression.c:2:30: warning: pointer/integer type mismatch in conditional expression ('int' and 'char *') [-Wconditional-type-mismatch]
findings/decl/pointer-typed-constant-expression.c:2:28: error: integer constant expression must have integer type, not 'char *'
findings/decl/pointer-typed-constant-expression.c:3:20: error: integer constant expression must have integer type, not 'char *'
findings/decl/pointer-typed-constant-expression.c:4:10: error: 'aligned' attribute requires integer constant
findings/decl/pointer-typed-constant-expression.c:5:20: error: size of array has non-integer type 'char *'
findings/decl/pointer-typed-constant-expression.c:6:15: error: integer constant expression must have integer type, not 'char *'
findings/decl/pointer-typed-constant-expression.c:7:30: error: vector_size attribute requires an integer constant
findings/decl/pointer-typed-constant-expression.c:8:30: error: 'aligned' attribute requires integer constant
1 warning and 9 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `size of array has non-integer type 'char *'`, `integer constant expression must
have integer type, not 'char *'`, `'aligned' attribute requires integer constant`, ... (the full pipeline stops after
four errors here; each line alone is refused by it and kept by the tape path).
Kept contexts: an array bound at file scope, in a block, a member, a parameter, a typedef, `sizeof(int[(char*)1])`, a
cast's type name; `[static (char*)1]`; an enumerator's value (file and block scope; `(int*)4`, `(void*)0`,
`1 ? 2 : (char*)0`, `0 ? (char*)0 : (char*)1`); a bit-field's width; `_Alignas((char*)8)` / C23 `alignas`;
`__attribute__((aligned((char*)8)))`; `vector_size((char*)16)`; an array designator. Other pointer forms kept as a
bound: `(void*)4`, `(char*)0 + 1`, `(void(*)(void))2`. Floating bounds (`int a[1.0]`, `(double)2`), `case (char*)1:`,
`_BitInt((char*)8)`, a bound that is an object's address leave.
Sibling with a warning only (`findings/decl/pointer-cast-folded-array-bound.c`; clang folds it and warns):

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/pointer-cast-folded-array-bound.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/pointer-cast-folded-array-bound.c -o n.o; echo rc=$?
findings/decl/pointer-cast-folded-array-bound.c:1:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
1 warning generated.
rc=0
$ clang -c findings/decl/pointer-cast-folded-array-bound.c -o c.o; echo rc=$?
findings/decl/pointer-cast-folded-array-bound.c:1:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]
1 warning generated.
rc=0
```

## C2. [CONTRACT] An assignment inside a constant expression (static initializer, array bound, case, _Static_assert)

Repro: `findings/decl/assignment-in-constant-expression.c`

```c
int y;
int x = (y = 1);
int a[(y = 1)];
_Static_assert((y = 1), "x");
int f(int c) { switch (c) { case (y = 1): return 1; } return 0; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/assignment-in-constant-expression.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/assignment-in-constant-expression.c -o n.o; echo rc=$?
findings/decl/assignment-in-constant-expression.c:2:12: error: initializer element is not a compile-time constant
findings/decl/assignment-in-constant-expression.c:3:5: error: variable length array declaration not allowed at file scope
findings/decl/assignment-in-constant-expression.c:4:19: error: expression is not an integer constant expression
findings/decl/assignment-in-constant-expression.c:5:37: error: expression is not an integer constant expression
4 errors generated.
rc=1
$ clang -c findings/decl/assignment-in-constant-expression.c -o c.o; echo rc=$?
findings/decl/assignment-in-constant-expression.c:2:12: error: initializer element is not a compile-time constant
findings/decl/assignment-in-constant-expression.c:3:5: error: variable length array declaration not allowed at file scope
findings/decl/assignment-in-constant-expression.c:4:19: error: static assertion expression is not an integral constant expression
findings/decl/assignment-in-constant-expression.c:5:37: error: expression is not an integer constant expression
4 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `initializer element is not a compile-time constant`, `variable length array
declaration not allowed at file scope`, `expression is not an integer constant expression`.
Kept alone: `int y; int x = (y = 1);`, `int x = y = 1;`, `int a[2] = { 1, (y = 2) };`, `struct S s = { (y = 2) };`,
a block's `static int x = (y = 1);`, `(s.a = 1)`, `(a[0] = 1)`, `(*&y = 1)`, `int a[(y = 1)];`, `case (y = 1):`,
`_Static_assert((y = 1), "x");`. `+=`, `++`, `(y, 1)` (tape.md "Strictness": comma leaves, #4282), an enumerator's
value, a bit-field's width, a pointer or floating assignment and `1 ? 2 : (y = 1)` leave.

## C3. [CONTRACT] A wide string literal initializing a char array

Repro: `findings/decl/wide-string-initializes-char-array.c`

```c
char b[4] = L"a";
unsigned char c[] = L"a";
struct S { char b[4]; } s = { L"a" };
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/wide-string-initializes-char-array.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/wide-string-initializes-char-array.c -o n.o; echo rc=$?
findings/decl/wide-string-initializes-char-array.c:1:13: error: invalid initializer
findings/decl/wide-string-initializes-char-array.c:2:21: error: invalid initializer
findings/decl/wide-string-initializes-char-array.c:3:31: error: invalid initializer
3 errors generated.
rc=1
$ clang -c findings/decl/wide-string-initializes-char-array.c -o c.o; echo rc=$?
findings/decl/wide-string-initializes-char-array.c:1:6: error: initializing char array with wide string literal
findings/decl/wide-string-initializes-char-array.c:2:15: error: initializing char array with wide string literal
findings/decl/wide-string-initializes-char-array.c:3:31: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'int[2]' [-Wint-conversion]
findings/decl/wide-string-initializes-char-array.c:3:31: error: initializer element is not a compile-time constant
4 errors generated.
rc=1
```

Expected: leave; clang: `initializing char array with wide string literal` (`--no-tape`: "invalid initializer").
Kept for `char`, `signed char`, `unsigned char`, sized or unsized, file scope and automatic, as a member's
initializer, and braced (`char b[4] = { L"a" };`, clang's -Wint-conversion error). `u"a"`/`U"a"` into a char array,
a narrow literal into an `int` array and `char *p = L"a";` leave.

## C4. [CONTRACT] A storage class or function specifier in a type name of _Generic, offsetof or va_arg

Repro: `findings/decl/storage-class-in-type-name.c`

```c
struct S { int a; };
int x = _Generic(1, static int: 1, default: 2);
unsigned long y = __builtin_offsetof(extern struct S, a);
int f(int n, ...) { __builtin_va_list ap; __builtin_va_start(ap, n); return __builtin_va_arg(ap, typedef int); }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/storage-class-in-type-name.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/storage-class-in-type-name.c -o n.o; echo rc=$?
findings/decl/storage-class-in-type-name.c:2:21: error: expected a type
findings/decl/storage-class-in-type-name.c:3:38: error: expected a type
findings/decl/storage-class-in-type-name.c:4:98: error: expected a type
3 errors generated.
rc=1
$ clang -c findings/decl/storage-class-in-type-name.c -o c.o; echo rc=$?
findings/decl/storage-class-in-type-name.c:2:21: error: type name does not allow storage class to be specified
findings/decl/storage-class-in-type-name.c:3:38: error: type name does not allow storage class to be specified
findings/decl/storage-class-in-type-name.c:4:98: error: type name does not allow storage class to be specified
3 errors generated.
rc=1
```

Expected: leave; clang: `type name does not allow storage class to be specified` (`--no-tape`: "expected a type").
Kept: a `_Generic` association with `static`, `extern`, `typedef`, `register`, `auto`, `inline`, `_Noreturn`,
`_Thread_local` or `_Alignas(8)` (the last is a clang *warning*, a `--no-tape` error); `__builtin_offsetof` with
`static`/`extern`/`typedef`/`inline`; `__builtin_va_arg` with `static`/`extern`/`typedef`. In a cast, `sizeof`,
`_Alignof`, a compound literal, `typeof`, `_Atomic(...)` and `__builtin_types_compatible_p` the path leaves.

## C5. [CONTRACT] va_arg of an incomplete type

Repro: `findings/decl/va-arg-incomplete-type.c`

```c
typedef struct S T; void f(int n, ...) { __builtin_va_list ap; __builtin_va_start(ap, n); (void)__builtin_va_arg(ap, T); }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/va-arg-incomplete-type.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/va-arg-incomplete-type.c -o n.o; echo rc=$?
findings/decl/va-arg-incomplete-type.c:1:119: error: incomplete type is not permitted here
1 error generated.
rc=1
$ clang -c findings/decl/va-arg-incomplete-type.c -o c.o; echo rc=$?
findings/decl/va-arg-incomplete-type.c:1:118: error: second argument to 'va_arg' is of incomplete type 'T' (aka 'struct S')
1 error generated.
rc=1
```

Expected: leave; clang: `second argument to 'va_arg' is of incomplete type`. Also kept for `union U` never declared.
`void`, a function type, `int[]`, an incomplete enum leave.

## C6. [CONTRACT] `void _Complex`

Repro: `findings/decl/complex-void.c`

```c
void _Complex *x;
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/complex-void.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/complex-void.c -o n.o; echo rc=$?
findings/decl/complex-void.c:1:6: error: '_Complex void' is invalid
1 error generated.
rc=1
$ clang -c findings/decl/complex-void.c -o c.o; echo rc=$?
findings/decl/complex-void.c:1:6: error: '_Complex void' is invalid
1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `'_Complex void' is invalid`. `short _Complex`, `long float _Complex`,
`_Complex struct S` leave.

## C7. [CONTRACT] A pointer constant as _Static_assert's condition / pointer difference as an enumerator (full pipeline refuses, clang accepts)

Repro: `findings/decl/static-assert-pointer-condition.c`

```c
_Static_assert((char*)1, "x");
enum E { A = (char*)4 - (char*)2 };
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/static-assert-pointer-condition.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/static-assert-pointer-condition.c -o n.o; echo rc=$?
findings/decl/static-assert-pointer-condition.c:1:22: error: expression is not an integer constant expression
findings/decl/static-assert-pointer-condition.c:2:14: error: invalid or unsupported declaration
2 errors generated.
rc=1
$ clang -c findings/decl/static-assert-pointer-condition.c -o c.o; echo rc=$?
rc=0
```

Here the tape path agrees with clang (silent) and the *full pipeline* is the stricter one (`expression is not an
integer constant expression`, "invalid or unsupported declaration"). By the contract's letter the kept unit must
compile silently with `--no-tape`; the fix probably belongs in the full pipeline.

# D. Dialects and keywords (CONTRACT)

## D1. [CONTRACT] `u8"..."` before C11 (where u8 is no prefix) is still read as a string

Repro: `findings/decl/u8-string-before-c11.c` (flags: `-std=c99`)

```c
const char *s = u8"a";
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c -std=c99 findings/decl/u8-string-before-c11.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape -std=c99 findings/decl/u8-string-before-c11.c -o n.o; echo rc=$?
findings/decl/u8-string-before-c11.c:1:17: error: use of undeclared identifier 'u8'
1 error generated.
rc=1
$ clang -c -std=c99 findings/decl/u8-string-before-c11.c -o c.o; echo rc=$?
findings/decl/u8-string-before-c11.c:1:17: error: use of undeclared identifier 'u8'
1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `use of undeclared identifier 'u8'` (the same with `-std=c89`, `gnu89`, `gnu99`).
Kept in an initializer, a return, an argument, `sizeof(u8"ab")`, `"a" u8"b"`, array initializers. Also kept before
C11: `unsigned c = U'a';` (clang: undeclared identifier 'U'). `u"a"`, `U"a"`, `u'a'`, `u8'a'` leave.

## D2. [CONTRACT, known #4591] C23 `u8"..."` typed char[] instead of unsigned char[] (existing open issue #4591)

Repro: `findings/decl/u8-string-c23-pointer-sign.c` (flags: `-std=c23`)

```c
const char *s = u8"a";
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c -std=c23 findings/decl/u8-string-c23-pointer-sign.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape -std=c23 findings/decl/u8-string-c23-pointer-sign.c -o n.o; echo rc=$?
findings/decl/u8-string-c23-pointer-sign.c:1:13: warning: initializing 'const char *' with an expression of type 'unsigned char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]
1 warning generated.
rc=0
$ clang -c -std=c23 findings/decl/u8-string-c23-pointer-sign.c -o c.o; echo rc=$?
findings/decl/u8-string-c23-pointer-sign.c:1:13: warning: initializing 'const char *' with an expression of type 'unsigned char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]
1 warning generated.
rc=0
```

Not new: #4591 has this and the `_Generic` difference. One more observable consequence not in the issue's text,
a run-time value: `findings/decl/u8-string-c23-value.c` under `-std=c23` (also `gnu23`, `c2x`) prints `-1 1` on the tape path and
`255 2` with clang -O0, clang -O2 and `--no-tape` (`int c = u8"\xff"[0];` reads a signed char).

## D3. [CONTRACT] C23 keywords accepted as identifiers under -std=c23: true, false, nullptr, constexpr, thread_local, typeof_unqual

Repro: `findings/decl/c23-keywords-as-identifiers.c` (flags: `-std=c23`)

```c
int true;
int false = 0;
int f(int nullptr);
struct S { int nullptr; int true; };
enum E { constexpr };
typedef int thread_local;
int typeof_unqual;
void g(void) { nullptr: ; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c -std=c23 findings/decl/c23-keywords-as-identifiers.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape -std=c23 findings/decl/c23-keywords-as-identifiers.c -o n.o; echo rc=$?
findings/decl/c23-keywords-as-identifiers.c:1:5: error: expected identifier or '('
findings/decl/c23-keywords-as-identifiers.c:2:5: error: expected identifier or '('
findings/decl/c23-keywords-as-identifiers.c:3:11: error: expected ')'
findings/decl/c23-keywords-as-identifiers.c:4:16: error: expected member name or ';' after declaration specifiers
findings/decl/c23-keywords-as-identifiers.c:5:10: error: expected identifier
findings/decl/c23-keywords-as-identifiers.c:7:18: error: expected '(' after 'typeof_unqual'
findings/decl/c23-keywords-as-identifiers.c:8:23: error: expected ';' after expression
7 errors generated.
rc=1
$ clang -c -std=c23 findings/decl/c23-keywords-as-identifiers.c -o c.o; echo rc=$?
findings/decl/c23-keywords-as-identifiers.c:1:5: error: expected identifier or '('
findings/decl/c23-keywords-as-identifiers.c:2:5: error: expected identifier or '('
findings/decl/c23-keywords-as-identifiers.c:3:11: error: invalid parameter name: 'nullptr' is a keyword
findings/decl/c23-keywords-as-identifiers.c:4:16: error: expected member name or ';' after declaration specifiers
findings/decl/c23-keywords-as-identifiers.c:4:15: error: expected ';' at end of declaration list
findings/decl/c23-keywords-as-identifiers.c:4:29: error: expected member name or ';' after declaration specifiers
findings/decl/c23-keywords-as-identifiers.c:4:28: error: expected ';' at end of declaration list
findings/decl/c23-keywords-as-identifiers.c:5:10: error: expected identifier
findings/decl/c23-keywords-as-identifiers.c:6:13: error: cannot combine with previous 'typedef' declaration specifier
findings/decl/c23-keywords-as-identifiers.c:6:1: warning: typedef requires a name [-Wmissing-declarations]
findings/decl/c23-keywords-as-identifiers.c:7:18: error: expected '(' after 'typeof_unqual'
findings/decl/c23-keywords-as-identifiers.c:8:23: error: expected ';' after expression
findings/decl/c23-keywords-as-identifiers.c:8:16: warning: expression result unused [-Wunused-value]
2 warnings and 11 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected identifier or '('`, `expected member name ...`, `invalid parameter name:
'nullptr' is a keyword`, ... (the full pipeline stops after the first errors; each line alone is refused by it and
kept by the path). Same with `-std=gnu23`.
Kept positions for `true`/`nullptr`: file-scope object, function name, typedef name, parameter (prototype and
definition), member, enumerator, tag, local, label. `false` (object, enumerator), `constexpr` (member, enumerator, tag,
`int constexpr = 1;`), `typeof_unqual` (object, member, parameter, enumerator), `typedef int thread_local;`.
`bool`, `static_assert`, `alignas`, `alignof`, `typeof` as identifiers leave.
Suspected cause: the keyword table (`c_tape_base.c`, the `BUSTER_TAPE_KW(...)` list near line 400) has C23's `bool`,
`thread_local`, `alignas`, `static_assert`, `alignof`, `typeof` but not `true`, `false`, `nullptr`, `constexpr`,
`typeof_unqual`, so they are plain identifiers.
Sibling with warnings/another error (`findings/decl/c23-thread-local-constexpr-declare-nothing.c`):

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c -std=c23 findings/decl/c23-thread-local-constexpr-declare-nothing.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape -std=c23 findings/decl/c23-thread-local-constexpr-declare-nothing.c -o n.o; echo rc=$?
findings/decl/c23-thread-local-constexpr-declare-nothing.c:1:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/c23-thread-local-constexpr-declare-nothing.c:2:1: warning: declaration does not declare anything [-Wmissing-declarations]
2 warnings generated.
rc=0
$ clang -c -std=c23 findings/decl/c23-thread-local-constexpr-declare-nothing.c -o c.o; echo rc=$?
findings/decl/c23-thread-local-constexpr-declare-nothing.c:1:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/c23-thread-local-constexpr-declare-nothing.c:2:5: error: 'constexpr' can only be used in variable declarations
1 warning and 1 error generated.
rc=1
```

## D4. [CONTRACT] Clang's extension keywords accepted as identifiers in every dialect (_BitInt, _Decimal32, _Imaginary, _Nonnull, __real__, ...)

Repro: `findings/decl/extension-keywords-as-identifiers.c`

```c
int _BitInt;
int _Decimal32;
int _Imaginary;
int _Nonnull;
int __real__;
int __imag__;
int __builtin_FILE;
int __builtin_bit_cast;
int __cdecl;
int __fp16;
int __ibm128;
int __nullptr;
int __private_extern__;
int f(int _Float16);
int g(int __extension__);
int h(int __bf16);
int _Thread_local;
int __thread;
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/extension-keywords-as-identifiers.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/extension-keywords-as-identifiers.c -o n.o; echo rc=$?
findings/decl/extension-keywords-as-identifiers.c:1:12: error: expected '('
findings/decl/extension-keywords-as-identifiers.c:5:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:6:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:7:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:8:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:12:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:15:11: error: invalid parameter name: '__extension__' is a keyword
7 errors generated.
rc=1
$ clang -c findings/decl/extension-keywords-as-identifiers.c -o c.o; echo rc=$?
findings/decl/extension-keywords-as-identifiers.c:1:12: error: expected '('
findings/decl/extension-keywords-as-identifiers.c:1:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:2:5: error: cannot combine with previous 'int' declaration specifier
findings/decl/extension-keywords-as-identifiers.c:2:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:3:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:4:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:5:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:6:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:7:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:8:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:9:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:10:5: error: cannot combine with previous 'int' declaration specifier
findings/decl/extension-keywords-as-identifiers.c:10:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:11:5: error: cannot combine with previous 'int' declaration specifier
findings/decl/extension-keywords-as-identifiers.c:11:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:12:5: error: expected identifier or '('
findings/decl/extension-keywords-as-identifiers.c:13:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:14:11: error: cannot combine with previous 'int' declaration specifier
findings/decl/extension-keywords-as-identifiers.c:15:11: error: invalid parameter name: '__extension__' is a keyword
findings/decl/extension-keywords-as-identifiers.c:16:11: error: cannot combine with previous 'int' declaration specifier
findings/decl/extension-keywords-as-identifiers.c:17:1: warning: declaration does not declare anything [-Wmissing-declarations]
findings/decl/extension-keywords-as-identifiers.c:18:1: warning: declaration does not declare anything [-Wmissing-declarations]
10 warnings and 12 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang refuse each line alone (`expected '('`, `cannot combine with previous 'int'
declaration specifier`, `expected identifier or '('`, ...; the full pipeline stops after the first seven here).
Probed 100 spellings x 6 positions (`decl/kw.txt`: file-scope object, member, parameter, enumerator, local, tag).
Kept in all six: `_BitInt`, `_Decimal32`, `_Decimal64`, `_Decimal128`, `_Imaginary`, `_Nonnull`, `_Nullable` (these
two as a parameter's name are BOTH-ACCEPT: `--no-tape` takes `int f(int _Nonnull);` too, section F),
`__real__`, `__imag__`, `__builtin_FILE`, `__builtin_LINE`, `__builtin_bit_cast`, `__cdecl`, `__stdcall`, `__fp16`,
`__ibm128`, `__nullptr`, `__objc_yes`, `__module_private__`, `__private_extern__`. Kept as a parameter's name only:
`_Float16`, `__bf16`, `__extension__` (`int f(int _Float16);`). `int _Thread_local;` and `int __thread;` are kept
where clang and `--no-tape` warn `declaration does not declare anything`.
Suspected cause: same table as D3 (no entry for these spellings); for the parameter-only three, the parameter's
declarator takes a type keyword as a name.

# E. Specifiers, qualifiers, attributes: diagnostics lost (CONTRACT)

## E1. [CONTRACT] A qualifier repeated after `*` or inside a parameter's `[]`: -Wduplicate-decl-specifier lost

Repro: `findings/decl/duplicate-qualifier-after-star.c`

```c
int *const const p = 0;
int *restrict restrict q;
int f(int a[const const]);
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/duplicate-qualifier-after-star.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/duplicate-qualifier-after-star.c -o n.o; echo rc=$?
findings/decl/duplicate-qualifier-after-star.c:1:12: warning: duplicate 'const' declaration specifier [-Wduplicate-decl-specifier]
findings/decl/duplicate-qualifier-after-star.c:2:15: warning: duplicate 'restrict' declaration specifier [-Wduplicate-decl-specifier]
findings/decl/duplicate-qualifier-after-star.c:3:19: warning: duplicate 'const' declaration specifier [-Wduplicate-decl-specifier]
3 warnings generated.
rc=0
$ clang -c findings/decl/duplicate-qualifier-after-star.c -o c.o; echo rc=$?
findings/decl/duplicate-qualifier-after-star.c:1:12: warning: duplicate 'const' declaration specifier [-Wduplicate-decl-specifier]
findings/decl/duplicate-qualifier-after-star.c:2:15: warning: duplicate 'restrict' declaration specifier [-Wduplicate-decl-specifier]
findings/decl/duplicate-qualifier-after-star.c:3:19: warning: duplicate 'const' declaration specifier [-Wduplicate-decl-specifier]
3 warnings generated.
rc=0
```

Expected: leave (warning). `const const int x;`, `const int const x;`, `volatile volatile`, `_Atomic _Atomic` among the
specifiers leave; only the declarator's qualifiers are missed.

## E2. [CONTRACT] `_Thread_local` / `_Atomic` on a declaration that only defines a tag: -Wmissing-declarations lost

Repro: `findings/decl/ignored-specifier-on-tag-declaration.c`

```c
_Thread_local struct S { int a; };
_Atomic struct T { int a; };
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/ignored-specifier-on-tag-declaration.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/ignored-specifier-on-tag-declaration.c -o n.o; echo rc=$?
findings/decl/ignored-specifier-on-tag-declaration.c:1:1: warning: '_Thread_local' ignored on this declaration [-Wmissing-declarations]
findings/decl/ignored-specifier-on-tag-declaration.c:2:1: warning: '_Atomic' ignored on this declaration [-Wmissing-declarations]
2 warnings generated.
rc=0
$ clang -c findings/decl/ignored-specifier-on-tag-declaration.c -o c.o; echo rc=$?
findings/decl/ignored-specifier-on-tag-declaration.c:1:1: warning: '_Thread_local' ignored on this declaration [-Wmissing-declarations]
findings/decl/ignored-specifier-on-tag-declaration.c:2:1: warning: '_Atomic' ignored on this declaration [-Wmissing-declarations]
2 warnings generated.
rc=0
```

Expected: leave (warning `'_Thread_local' ignored on this declaration`). Also C23 `thread_local struct S {...};`.
`static`/`extern`/`const`/`volatile`/`inline`/`typedef`/`register`/`auto`/`_Alignas` before a tag-only declaration leave.

## E3. [CONTRACT] `register ... __asm__("nosuch")`: unknown register name

Repro: `findings/decl/register-asm-unknown-register.c`

```c
void f(void) { register int x __asm__("nosuch") = 0; (void)x; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/register-asm-unknown-register.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/register-asm-unknown-register.c -o n.o; echo rc=$?
findings/decl/register-asm-unknown-register.c:1:39: error: unknown register name 'nosuch' in asm
1 error generated.
rc=1
$ clang -c findings/decl/register-asm-unknown-register.c -o c.o; echo rc=$?
findings/decl/register-asm-unknown-register.c:1:39: error: unknown register name 'nosuch' in asm
1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `unknown register name 'nosuch' in asm`. (#4332 fixed the clobber-list form
`asm("" ::: "notareg")`; the register variable's label is not checked.) `register long x __asm__("xyz");` kept too;
an empty name, `register char x __asm__("rax")`, a double in `rax` leave.

## E4. [CONTRACT] Arguments on attributes that take none (weak, const, pure, noreturn, used)

Repro: `findings/decl/attribute-arguments-on-argumentless.c`

```c
int x __attribute__((weak(1)));
int f(void) __attribute__((const(1)));
int g(void) __attribute__((pure(1)));
void h(void) __attribute__((noreturn(1)));
static int u __attribute__((used(1)));
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-arguments-on-argumentless.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-arguments-on-argumentless.c -o n.o; echo rc=$?
findings/decl/attribute-arguments-on-argumentless.c:1:22: error: 'weak' attribute takes no arguments
findings/decl/attribute-arguments-on-argumentless.c:2:28: error: 'const' attribute takes no arguments
findings/decl/attribute-arguments-on-argumentless.c:3:28: error: 'pure' attribute takes no arguments
findings/decl/attribute-arguments-on-argumentless.c:4:29: error: 'noreturn' attribute takes no arguments
findings/decl/attribute-arguments-on-argumentless.c:5:29: error: 'used' attribute takes no arguments
5 errors generated.
rc=1
$ clang -c findings/decl/attribute-arguments-on-argumentless.c -o c.o; echo rc=$?
findings/decl/attribute-arguments-on-argumentless.c:1:22: error: 'weak' attribute takes no arguments
findings/decl/attribute-arguments-on-argumentless.c:2:28: error: 'const' attribute takes no arguments
findings/decl/attribute-arguments-on-argumentless.c:3:28: error: 'pure' attribute takes no arguments
findings/decl/attribute-arguments-on-argumentless.c:4:29: error: 'noreturn' attribute takes no arguments
findings/decl/attribute-arguments-on-argumentless.c:5:29: error: 'used' attribute takes no arguments
5 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `'weak' attribute takes no arguments`, ... `unused(1)`, `noinline(1)`, `cold(1)`,
`packed(1)` leave.

## E5. [CONTRACT] `mode` with no, a numeric, a string or two arguments

Repro: `findings/decl/attribute-mode-arguments.c`

```c
typedef int A __attribute__((mode));
typedef int B __attribute__((mode(8)));
typedef int C __attribute__((mode("DI")));
typedef int D __attribute__((mode(DI, SI)));
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-mode-arguments.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-mode-arguments.c -o n.o; echo rc=$?
findings/decl/attribute-mode-arguments.c:1:30: error: 'mode' attribute takes one argument
findings/decl/attribute-mode-arguments.c:2:30: error: 'mode' attribute requires an identifier
findings/decl/attribute-mode-arguments.c:3:30: error: 'mode' attribute requires an identifier
findings/decl/attribute-mode-arguments.c:4:39: error: use of undeclared identifier 'SI'
4 errors generated.
rc=1
$ clang -c findings/decl/attribute-mode-arguments.c -o c.o; echo rc=$?
findings/decl/attribute-mode-arguments.c:1:30: error: 'mode' attribute takes one argument
findings/decl/attribute-mode-arguments.c:2:30: error: 'mode' attribute requires an identifier
findings/decl/attribute-mode-arguments.c:3:30: error: 'mode' attribute requires an identifier
findings/decl/attribute-mode-arguments.c:4:39: error: use of undeclared identifier 'SI'
4 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `'mode' attribute takes one argument`, `'mode' attribute requires an identifier`,
`use of undeclared identifier 'SI'`. (#4332 has `mode(XX)`, #4351 the type mismatch; these argument shapes are not
in them.)

## E6. [CONTRACT] `alias` on a local, a parameter, a typedef, a member; two aliases

Repro: `findings/decl/attribute-alias-wrong-subject.c`

```c
int y;
void f(void) { int x __attribute__((alias("y"))); }
void g(int x __attribute__((alias("y"))));
typedef int T __attribute__((alias("y")));
struct S { int a __attribute__((alias("y"))); };
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-alias-wrong-subject.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-alias-wrong-subject.c -o n.o; echo rc=$?
findings/decl/attribute-alias-wrong-subject.c:2:37: error: 'alias' attribute only applies to functions and global variables
findings/decl/attribute-alias-wrong-subject.c:3:29: error: 'alias' attribute only applies to functions and global variables
findings/decl/attribute-alias-wrong-subject.c:4:30: error: 'alias' attribute only applies to functions and global variables
findings/decl/attribute-alias-wrong-subject.c:5:33: error: 'alias' attribute only applies to functions and global variables
4 errors generated.
rc=1
$ clang -c findings/decl/attribute-alias-wrong-subject.c -o c.o; echo rc=$?
findings/decl/attribute-alias-wrong-subject.c:2:37: error: 'alias' attribute only applies to functions and global variables
findings/decl/attribute-alias-wrong-subject.c:3:29: error: 'alias' attribute only applies to functions and global variables
findings/decl/attribute-alias-wrong-subject.c:4:30: error: 'alias' attribute only applies to functions and global variables
findings/decl/attribute-alias-wrong-subject.c:5:33: error: 'alias' attribute only applies to functions and global variables
4 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `'alias' attribute only applies to functions and global variables`.
Two aliases on one function (`findings/decl/attribute-alias-twice.c`; clang: "definition 'f' cannot also be an
alias") and an alias whose type differs from its target's (`findings/decl/attribute-alias-type-mismatch.c`,
-Wattribute-alias) are kept too:

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-alias-twice.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-alias-twice.c -o n.o; echo rc=$?
findings/decl/attribute-alias-twice.c:1:92: error: definition 'f' cannot also be an alias
1 error generated.
rc=1
$ clang -c findings/decl/attribute-alias-twice.c -o c.o; echo rc=$?
findings/decl/attribute-alias-twice.c:1:92: error: definition 'f' cannot also be an alias
1 error generated.
rc=1
```
```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-alias-type-mismatch.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-alias-type-mismatch.c -o n.o; echo rc=$?
findings/decl/attribute-alias-type-mismatch.c:1:54: warning: alias and aliasee have different types 'long (int)' and 'int (void)' [-Wattribute-alias]
1 warning generated.
rc=0
$ clang -c findings/decl/attribute-alias-type-mismatch.c -o c.o; echo rc=$?
findings/decl/attribute-alias-type-mismatch.c:1:54: warning: alias and aliasee have different types 'long (int)' and 'int (void)' [-Wattribute-alias]
1 warning generated.
rc=0
```

## E7. [CONTRACT] `format` with an out-of-range index on a function pointer or a function typedef

Repro: `findings/decl/attribute-format-on-pointer-or-typedef.c`

```c
int (*p)(const char *, ...) __attribute__((format(printf, 3, 4)));
typedef int F(const char *, ...) __attribute__((format(printf, 3, 4)));
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-format-on-pointer-or-typedef.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-format-on-pointer-or-typedef.c -o n.o; echo rc=$?
findings/decl/attribute-format-on-pointer-or-typedef.c:1:44: error: 'format' attribute parameter 2 is out of bounds
findings/decl/attribute-format-on-pointer-or-typedef.c:2:49: error: 'format' attribute parameter 2 is out of bounds
2 errors generated.
rc=1
$ clang -c findings/decl/attribute-format-on-pointer-or-typedef.c -o c.o; echo rc=$?
findings/decl/attribute-format-on-pointer-or-typedef.c:1:44: error: 'format' attribute parameter 2 is out of bounds
findings/decl/attribute-format-on-pointer-or-typedef.c:2:49: error: 'format' attribute parameter 2 is out of bounds
2 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `'format' attribute parameter 2 is out of bounds`. On a function declaration the
same indices leave.

## E8. [CONTRACT] `vector_size` on an enum

Repro: `findings/decl/attribute-vector-size-enum.c`

```c
enum E { A }; typedef enum E V __attribute__((vector_size(16)));
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-vector-size-enum.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-vector-size-enum.c -o n.o; echo rc=$?
findings/decl/attribute-vector-size-enum.c:1:47: error: invalid vector element type 'enum E'
1 error generated.
rc=1
$ clang -c findings/decl/attribute-vector-size-enum.c -o c.o; echo rc=$?
findings/decl/attribute-vector-size-enum.c:1:47: error: invalid vector element type 'enum E'
1 error generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `invalid vector element type 'enum E'`. Pointer, struct, `_Bool`, array and
`long double` elements leave.

## E9. [CONTRACT] `error(5)`, `malloc(5)`: wrong argument kinds

Repro: `findings/decl/attribute-error-malloc-arguments.c`

```c
void f(void) __attribute__((error(5)));
void *g(void) __attribute__((malloc(5)));
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-error-malloc-arguments.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-error-malloc-arguments.c -o n.o; echo rc=$?
findings/decl/attribute-error-malloc-arguments.c:1:35: error: expected string literal as argument of 'error' attribute
findings/decl/attribute-error-malloc-arguments.c:2:37: error: 'malloc' argument for deallocator is not a function
2 errors generated.
rc=1
$ clang -c findings/decl/attribute-error-malloc-arguments.c -o c.o; echo rc=$?
findings/decl/attribute-error-malloc-arguments.c:1:35: error: expected string literal as argument of 'error' attribute
findings/decl/attribute-error-malloc-arguments.c:2:37: error: 'malloc' argument for deallocator is not a function
2 errors generated.
rc=1
```

Expected: leave; `--no-tape`/clang: `expected string literal as argument of 'error' attribute`,
`'malloc' argument for deallocator is not a function`.

## E10. [CONTRACT] Attributes on the wrong kind of entity: -Wignored-attributes lost (weak on a member/struct/enum, returns_nonnull and noescape on an object, noescape on a non-pointer parameter, visibility on a typedef, warn_unused_result on an object)

Repro: `findings/decl/attribute-ignored-warnings.c`

```c
struct S { int a __attribute__((weak)); } __attribute__((weak));
enum E { A } __attribute__((weak));
int *x __attribute__((returns_nonnull));
int *y __attribute__((noescape));
void f(int a __attribute__((noescape)));
typedef int T __attribute__((visibility("hidden")));
int z __attribute__((warn_unused_result));
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-ignored-warnings.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-ignored-warnings.c -o n.o; echo rc=$?
findings/decl/attribute-ignored-warnings.c:1:33: warning: 'weak' attribute only applies to variables, functions, and classes [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:1:58: warning: 'weak' attribute only applies to variables, functions, and classes [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:2:29: warning: 'weak' attribute only applies to variables, functions, and classes [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:3:23: warning: 'returns_nonnull' attribute only applies to Objective-C methods and functions [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:4:23: warning: 'noescape' attribute only applies to parameters [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:5:29: warning: 'noescape' attribute only applies to pointer arguments [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:6:30: warning: 'visibility' attribute ignored [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:7:22: warning: 'warn_unused_result' attribute only applies to Objective-C methods, enums, structs, unions, classes, functions, function pointers, and typedefs [-Wignored-attributes]
8 warnings generated.
rc=0
$ clang -c findings/decl/attribute-ignored-warnings.c -o c.o; echo rc=$?
findings/decl/attribute-ignored-warnings.c:1:33: warning: 'weak' attribute only applies to variables, functions, and classes [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:1:58: warning: 'weak' attribute only applies to variables, functions, and classes [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:2:29: warning: 'weak' attribute only applies to variables, functions, and classes [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:3:23: warning: 'returns_nonnull' attribute only applies to Objective-C methods and functions [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:4:23: warning: 'noescape' attribute only applies to parameters [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:5:29: warning: 'noescape' attribute only applies to pointer arguments [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:6:30: warning: 'visibility' attribute ignored [-Wignored-attributes]
findings/decl/attribute-ignored-warnings.c:7:22: warning: 'warn_unused_result' attribute only applies to Objective-C methods, enums, structs, unions, classes, functions, function pointers, and typedefs [-Wignored-attributes]
8 warnings generated.
rc=0
```

Expected: leave (each line warns in `--no-tape` and clang, and is kept alone).

## E11. [CONTRACT] An attribute between a definition's declarator and its body: -Wgcc-compat lost

Repro: `findings/decl/attribute-after-definition-declarator.c`

```c
int f(void) __attribute__((unused)) { return 0; }
```

```
$ BUSTER_TEST_TAPE_BAILS=bails ./compiler-release -c findings/decl/attribute-after-definition-declarator.c -o t.o; echo "rc=$? bails=$(cat bails 2>/dev/null)"; readelf -p .comment t.o | grep -o 'buster tape'
rc=0 bails=
buster tape
$ ./compiler-release -c --no-tape findings/decl/attribute-after-definition-declarator.c -o n.o; echo rc=$?
findings/decl/attribute-after-definition-declarator.c:1:28: warning: GCC does not allow 'unused' attribute in this position on a function definition [-Wgcc-compat]
1 warning generated.
rc=0
$ clang -c findings/decl/attribute-after-definition-declarator.c -o c.o; echo rc=$?
findings/decl/attribute-after-definition-declarator.c:1:28: warning: GCC does not allow 'unused' attribute in this position on a function definition [-Wgcc-compat]
1 warning generated.
rc=0
```

Expected: leave (warning `GCC does not allow 'unused' attribute in this position on a function definition`).

# F. Both paths silent or accepting where clang refuses or warns (BOTH-ACCEPT / BOTH-SILENT, brief)

Each is kept by the tape path, silent with `--no-tape`, and diagnosed by clang 23.1.8 (probe names in `decl/*.txt`).

BOTH-ACCEPT (clang errors):
- `_Alignas(16) int x; _Alignas(8) int x;` : "redeclaration has different alignment requirement (8 vs 16)".
- `int f(void) __asm__("g") { return 0; }` : "expected ';' after top level declarator" (asm label on a definition).
- `int x __attribute__((unused)) __asm__("a");` and `int x __asm__("a") __asm__("a");` : "expected ';' after top level
  declarator".
- `int __builtin_abs(int x) { return x; }` : "definition of builtin function"; `int __builtin_memcpy;` and
  `int __builtin_expect;` : "redefinition ... as different kind of symbol".
- `void g(void) __attribute__((error("no"))); void f(void) { g(); }` : "call to 'g' declared with 'error' attribute".
- `-std=c23`: `int f(int constexpr);` : "function parameter cannot be constexpr".
- `int f(int _Nonnull);`, `int f(int _Nullable);` : nullability specifier on a non-pointer.

BOTH-SILENT (clang warns by default):
- `_Static_assert(1);` before C23 (-Wc23-extensions "'_Static_assert' with no message").
- `_Noreturn int main(void) { for (;;) {} }` (-Wmain).
- `-std=c89`/`gnu89`: `for (int i = 0; ...)` (-Wgcc-compat "GCC does not allow variable declarations in for loop
  initializers before C99").
- `packed` on an object, a typedef, a parameter, a local (the README's known one is `packed` on a function).
- `int f(void) __attribute__((returns_nonnull));`, `void f(int) __attribute__((sentinel));`,
  `void f(void) __attribute__((warn_unused_result));` (-Wignored-attributes).
- `void g(void) __attribute__((warning("no"))); void f(void) { g(); }` (-Wattribute-warning).
- `typedef int F(void); typedef const F G;` (-Wignored-qualifiers; sibling of the known `const F f;`).
- `int __VA_OPT__;` (-Wvariadic-macros family: "__VA_OPT__ can only appear in the expansion of a variadic macro").
- A declaration after `case`/`default`/a label, a label before `}` (known, README).

# G. Probed without a finding (the path leaves, or all three agree)

About 3,050 distinct single-violation units (4,500 runs counting dialects) (`decl/b1..b11.txt`, `decl/d_common.txt` under seven `-std` values, `decl/k23.txt`,
`decl/kw.txt`, `decl/u.txt`). No wrong-accept found in:
- missing `;` between declarations at file scope, in blocks, after tag bodies (other than two tag specifiers run
  together), after initializers, before statements; unbalanced braces/parentheses; stray tokens after declarators;
- enumerator lists (missing/double/leading commas, non-identifiers, duplicates at file scope, overflow, values out
  of range, forward enums, tag kind mismatches); C23 fixed underlying types (all leave);
- array bounds that are negative, zero with initializers, floating, non-constant at file scope, huge; arrays of
  void/functions/incomplete types; functions returning arrays/functions; VLAs with static storage or initializers;
- specifier combinations (`long float`, `unsigned double`, `int int`, typedef names with other specifiers, ...),
  storage classes in the wrong scope, two storage classes, `inline`/`_Noreturn`/`_Thread_local` misuse,
  `_Alignas` misuse (other than A9/C1), `_Atomic(...)` misuse, `__auto_type` misuse;
- file-scope redeclarations: conflicting object types, function return/parameter conflicts, prototypes against K&R
  definitions, static after extern, redefinitions with initializers, block-scope extern conflicts, builtin
  redeclarations with other types, K&R definition constraints, `main` signatures;
- struct/union: duplicate members (also through anonymous members), incomplete or self-containing members,
  flexible array member placement/initialization, bit-field types and widths (other than a pointer-typed width),
  storage classes on members, function members;
- initializers: too many elements, designators out of range/unknown/duplicated, non-constant static initializers
  (calls, object reads, address arithmetic), strings too long, arrays from pointers/arrays/scalars, scalar braces;
- labels (duplicate, undeclared, `__label__`), jumps into VLA scopes, typedef/tag/label name spaces;
- `_Static_assert` syntax and failures, `_Generic` constraints (duplicate/compatible associations, no match,
  incomplete/function/VLA types; 60 type-selection probes: none flagged), `sizeof`/`_Alignof`/`offsetof` of bad
  operands in array bounds;
- unknown attributes; `aligned`, `section`, `cleanup`, `nonnull`, `format` on functions, `weak`/`weakref` linkage,
  `vector_size` values, `visibility` values, `constructor`, `alloc_size`, `ifunc`, `tls_model`, deprecated uses;
- dialects: implicit int and implicit function declarations (c89/gnu89/c99+), `//` comments in c89, `inline`/
  `restrict` as identifiers before C99, C23 `bool`/`static_assert`/`alignas`/`typeof`/`auto`/`constexpr`
  declarations/`nullptr` conversions/`[[...]]` attributes/`{}` initializers/`_BitInt`, unnamed parameters, K&R
  definitions under c23.
