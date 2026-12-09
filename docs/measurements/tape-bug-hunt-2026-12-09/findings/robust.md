# robust: crash / hang / limits / wrong accepts found by fuzzing the tape path

Binary: `build/tapehunt/compiler-release` (B below). Drivers: `build/tapehunt/robust/fz.py` (mutation fuzzer, tape vs
`--no-tape`: exit status, stderr, signals, time, peak RSS), `robust/lim.py` (limit/scale generators), `robust/red.py`
(reducer). Note for anyone reusing them: `ulimit -v 8000000` makes the tape path leave every unit silently
(bail reason "the driver's setup"; it reserves 16-20 GB of address space), so the drivers watch RSS instead.

No issue search (see each entry) found an existing report.

### Index (worst first)

| # | Class | One line | Repro (under findings/robust/) |
|---|---|---|---|
| R16 | CRASH, valid code | wide/UTF literal (`L"..."`, `u8"..."`, `L'x'`, ...) whose prefix ended a front segment: SIGSEGV in `front_sink_retract`; 12-39% of generated 3-10 KB files with wide strings | crash-wide-literal-at-segment-end.c, crash-wide-literal-realistic.c, crash-prefix-at-segment-end-short.c |
| R15 | CRASH, valid code | `int`/`long` in an IND_SLOT operand (over-aligned local; 8 pending globals) converted to `float`/`double`: SIGSEGV. Same cause as codegen.md 1 (found separately) | crash-overaligned-int-to-double.c, crash-spilled-int-to-double.c |
| R23 | MISCOMPILE | frames of 2 GiB or more kept; frame size and `rbp` displacements wrap | frame-2gib-one-local.c, frame-over-2gib-two-locals.c |
| R9 | MISCOMPILE | lone CR is white space, not a line end (same as pp.md 12, found separately) | cr-*.c |
| R10 | MISCOMPILE | skipped group: `#/* c */else` not seen | skipped-comment-after-hash.c, skipped-comment-endif.c |
| R11 | MISCOMPILE | skipped group: NUL next to `#` hides the directive | skipped-nul-before-hash.c |
| R17 | CRASH, invalid input | `-1 += 1` (compound assignment to a negative constant) | crash-compound-assign-negative-constant.c |
| R18 | CRASH, invalid input | FENV_ACCESS ON + `__builtin_constant_p(1.0/)` | crash-fenv-constant-p-missing-operand.c |
| R14 | HANG | FIFO as input blocks in `open()` (same as driver.md 3) | fifo-input-hang.sh |
| R8 | HANG (quadratic) | `front_unalias` walks every macro per `#define` of an aliased name: 16 s for 80,000 lines | (generator in the entry) |
| R1 | CONTRACT | bad UCN in a skipped group kept | skipped-ucn-far-from-hash.c |
| R2 | CONTRACT | unreferenced static `nodebug` function's body unchecked | nodebug-static-unchecked-body.c |
| R3 | CONTRACT | `{,}`, `{1,,2}` kept (overlaps decl.md A11) | empty-initializer-element.c |
| R4 | CONTRACT | `struct S { int a,,b; };` kept | empty-member-declarator.c |
| R5 | CONTRACT | `_Generic(1, :0)` kept | generic-empty-type.c |
| R6 | CONTRACT | qualifier-only member kept (same as decl.md A5) | member-implicit-int.c |
| R7 | CONTRACT (limit) | `#if` with 1,024+ `!` kept | if-1024-nots.c |
| R12 | CONTRACT | `_Static_assert(1,);` kept | static-assert-empty-message.c |
| R13 | CONTRACT | assignment in a constant initializer kept (overlaps decl.md C2) | assignment-in-constant-initializer.c |
| R21 | CONTRACT | `_Atomic( )void *p;` kept | atomic-empty-parens.c |
| R22 | CONTRACT | `#if defined(A E)` with empty macro `E` kept | defined-with-empty-macro-after-name.c |
| R19 | both paths crash (full pipeline) | `-std=c89`, `void f(inline x);`: SIGFPE | full-pipeline-sigfpe-c89-inline-parameter.c |
| R20 | both paths crash (full pipeline) | `_Generic` arms with shifts + unterminated function: SIGSEGV | full-pipeline-segv-generic-shift.c |

---

## R1. CONTRACT: a universal character name clang refuses, in a skipped group, is kept when no `#` is within its 64-byte block

Repro: `findings/robust/skipped-ucn-far-from-hash.c`

```c
#if 0
int A = 1; /* the rest of this line is longer than one 64-byte block */
#endif
int x;
```

```
$ B -c skipped-ucn-far-from-hash.c -o u.o; echo $?          # tape
0                                                            # kept: .comment has "buster tape"
$ B -c --no-tape skipped-ucn-far-from-hash.c -o u.o; echo $?
skipped-ucn-far-from-hash.c:2:5: error: character 'A' cannot be specified by a universal character name
1
$ clang -c skipped-ucn-far-from-hash.c    # the same error, exit 1
```

Boundary: with a short line (`int A = 1;` then `#endif` on the next line) the path leaves correctly
("a universal character name clang refuses, in a skipped group"). `#if 0\nA` + n `A`s + `\n#endif\n`: leaves for
n <= 50, keeps for n >= 56 (the `#` of `#endif` is then outside the 64 bytes the scan loads at the `#if` line's
newline). `#if 0\n` + pre `A`s + ` A\n#endif`: kept for pre = 57..60, leaves for pre <= 50 and pre >= 64.
Same for `\U`, and for a UCN on the second line of a spliced line.

Cause: `front_skip_scan` (c_tape_front.c:9318). Its "quiet stretch" jump (c_tape_front.c:9366-9382) is taken when the
current 64 bytes hold no `#`, `%` or `R"`: it goes straight to the next mark (`front_skip_mark`) and never looks at the
backslashes of the block it jumps from, so `front_skip_name` (c_tape_front.c:8993, called only from the odd-place
branch at :9650) is not reached. The other odd-place checks keyed on a backslash are skipped the same way, e.g.
"a backslash and its newline apart" (no diagnostic there in the full pipeline, so harmless).

## R2. CONTRACT: the body of a `static` `nodebug` function nothing refers to is never checked

Repro: `findings/robust/nodebug-static-unchecked-body.c`

```c
static int __attribute__((__nodebug__)) four(void){ this is not C at all ((( }
int g(void) { return 1; }
```

```
$ B -c nodebug-static-unchecked-body.c -o u.o; echo $?
0                                                            # kept
$ B -c --no-tape nodebug-static-unchecked-body.c -o u.o; echo $?
...:1:57: error: expected ';' after expression
...:1:53: error: use of undeclared identifier 'this'
... 11 errors generated.
1
```

Boundary: without the attribute the path leaves ("a name that isn't declared"); `static __inline` +
`__always_inline__` without `nodebug` leaves too. With `nodebug`, any token soup with balanced braces is accepted
(found as `static v4i __attribute__((__nodebug__)) four(){(2}`), and so is anything the full pipeline warns about.
A referenced one is compiled at the unit's end and leaves as it should.

Cause: documented design (docs/tape-path.md:322, "A static `nodebug` function's body is set aside as tokens at its
definition and compiled at the unit's end only where something referred to its symbol"), `tape_cc_defer`
(c_tape_cc.c:6982): the body is copied by brace depth alone and dropped if unused. The doc says nothing of the bodies
being unchecked, and the attribute is honoured in the user's own file, not only in system headers
(related: #4389 on deferring system-header raw functions).

## R3. CONTRACT: an empty element in a braced initializer (`{,}`, `{1,,2}`) is kept

Repro: `findings/robust/empty-initializer-element.c`

```c
int a[] = {,};
struct S { int a, b; } s = {1,,2};
int f(int x) { int v[2] = {x,,x}; return v[0] + (int[]){1,,2}[0]; }
```

```
$ B -c empty-initializer-element.c -o u.o; echo $?
0                                                            # kept
$ B -c --no-tape empty-initializer-element.c -o u.o; echo $?
...:1:12: error: expected expression
...:2:31: error: expected expression
...:3:30: error: expected expression
1
```

Boundary: arrays and structs, file scope and locals (constant and run-time elements), nested lists
(`int a[2][2]={{,},{1,,}};`), designated lists (`{[0]=1,,[1]=2}`), compound literals that have at least one
expression. Leaves correctly: a scalar's `int a = {,};`, `{[0]=,}`, a compound literal with no expression at all
(`(int[]){,}`), call arguments `g(1,,2)`, `enum E {A,,B};`, `int f(int,,int);`, `int x,,y;`.
Found by a macro that expands to a comma: `#define DEAD ,` / `int a[] = { DEAD };`.

## R4. CONTRACT: `struct S { int a,,b; };` (an empty member declarator) is kept

Repro: `findings/robust/empty-member-declarator.c`

```
$ B -c empty-member-declarator.c -o u.o; echo $?
0
$ B -c --no-tape empty-member-declarator.c -o u.o; echo $?
...:1:18: error: expected member name or ';' after declaration specifiers
1
```

(`int x,,y;` at file scope leaves: "a declaration without a name".)

## R5. CONTRACT: `_Generic(1, :0)` (an association with no type) is kept

Repro: `findings/robust/generic-empty-type.c`

```c
int f(void) { return _Generic(1, :0); }
```

```
$ B -c generic-empty-type.c -o u.o; echo $?
0
$ B -c --no-tape generic-empty-type.c -o u.o; echo $?
...:1:34: error: expected a type
1
```

Boundary: kept when the empty association is the only one, or is followed by `default:` (`_Generic(1,:0,default:1)`),
at file scope too (`int x = _Generic(1,:0);`). Leaves when another typed association is present
(`_Generic(1,:0,int:1)`, `_Generic(1,int:1,:0)`), for two empty ones, and for a non-int controlling expression
(`_Generic(1.0,:0)`: "a _Generic that no association answers"): the missing type reads as `int`.

## R6. CONTRACT: a struct/union member declared with qualifiers alone (implicit int) is kept

Repro: `findings/robust/member-implicit-int.c`

```c
struct B { const a; volatile *p; const volatile c : 3; };
```

```
$ B -c member-implicit-int.c -o u.o; echo $?
0
$ B -c --no-tape member-implicit-int.c -o u.o; echo $?
...:1:18: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]
(three of them)
1
```

Boundary: `const`, `volatile`, `__extension__ const`, with a name, a pointer, an array, a bit-field or an unnamed
bit-field (`struct Bits{volatile:3;};`), in unions too. Outside a record the path leaves (`const a;`,
`int f(const a)`, a local `const a = 1;`: "declaration specifiers repeated, that don't combine, or without a type").
`restrict a;`, `_Atomic a;`, `static a;`, `a;` in a record leave for other reasons.

## R7. CONTRACT (limit mismatch): `#if` with 1,024 or more `!` before an operand is kept; the full pipeline refuses it

Repro: `findings/robust/if-1024-nots.c` (`python3 -c "print('#if '+'!'*1024+'1\nint x;\n#endif')"`)

```
$ B -c if-1024-nots.c -o u.o; echo $?
0
$ B -c --no-tape if-1024-nots.c -o u.o; echo $?
if-1024-nots.c:1:1029: error: preprocessor expression nests too deeply
1
$ clang -c if-1024-nots.c; echo $?     # 0, silent
```

Boundary: 1,023 `!` pass both; 1,024 and up (tried to 1,000,000) only the tape path. `-`, `~`, `+` chains and
parentheses of that depth are refused by both. Cause: `front_condition_simple` (c_tape_front.c:8122) counts `!` in a
loop with no bound, while the full pipeline's evaluator has `BUSTER_PP_EXPRESSION_DEPTH` 1024
(c_preprocessor_impl.c:13153). Either is defensible alone (clang accepts the unit); the two disagree.

## R8. HANG (quadratic): defining a macro whose name earlier `#define A B` aliases named costs a walk of every macro

Generator (no file saved):
`python3 -c "n=40000;print(''.join('#define A%d B%d\n'%(i,i) for i in range(n))+''.join('#define B%d 1\n'%i for i in range(n))+'int y;')" > f.c`

```
n = 40,000 (1.2 MB):   tape 16.3 s (kept)   --no-tape 0.07 s
```

A plain chain is the same thing (`#define M0 M1`, `#define M1 M2`, ... defined in that order):

```
N       tape      --no-tape
10,000  0.33 s    0.03 s
20,000  0.83 s    0.04 s
40,000  3.95 s    0.05 s
80,000  15.55 s   0.12 s
100,000 18.5 s    0.07 s        (2.6 MB of source)
```

The time quadruples as N doubles, so 1,000,000 such lines would take about half an hour. Not slow: the same
definitions in the other order (target first), bodies that are not a lone name (`#define M0 (M1)`), 40,000 aliases
whose targets are never defined.

Cause (gdb, three samples all in it): `front_unalias` (c_tape_front.c:4483), called from `front_define_from`
(c_tape_front.c:5164) for every definition of a name that has `BUSTER_FRONT_SLOT_ALIASED`: it loops over all
`F->macro_count` macros, scalar, to find the ones whose whole body is that name. Related but different: #4369
(nested function-like calls in arguments), #4376 (closed; `#x` uses).

---

## R9. MISCOMPILE: a lone carriage return is white space to the tape front, a line's end to clang, gcc and the full pipeline

A `\r` not followed by `\n` ends a line for clang (and gcc, and `--no-tape`). The tape front takes it for a blank
(`front_is_blank`, c_tape_front.c:1186, has `'\r'`; its line ends are `'\n'` alone), keeps the unit silently, and
compiles different code. Every repro below is silent under clang (no warning), kept by the path (`kept=yes`), and
prints a different number. The `\r` is written `<CR>` here; the files hold the byte.

| repro (findings/robust/) | source (inside `main`, `int r = 1;` before, `printf("%d\n", r)` after) | tape | `--no-tape`, clang -O0, clang -O2 |
|---|---|---|---|
| `cr-ends-line-comment.c` | `int r = 1; // one<CR>    r = 2;` | 1 | 2 |
| `cr-ends-define.c` | `#define UNUSED 1<CR>    r = 2;` | 1 | 2 |
| `cr-ends-pragma.c` | `#pragma unknown_thing<CR>    r = 2;` | 1 | 2 |
| `cr-before-skipped-else.c` | `#if 0` / `    r = 3;<CR>#else` / `    r = 2;` / `#endif` | 1 | 2 |
| `cr-line-number.c` | `printf("%d\n", <CR><CR> __LINE__);` | 4 | 6 |

```
$ cat -A cr-ends-line-comment.c
#include <stdio.h>$
int main(void)$
{$
    int r = 1; // one^M    r = 2;$
    printf("%d\n", r);$
    return 0;$
}$
$ B -c cr-ends-line-comment.c -o t.o && clang t.o -o t && ./t
1
$ B -c --no-tape cr-ends-line-comment.c -o n.o && clang n.o -o n && ./n
2
$ clang -O0 cr-ends-line-comment.c -o c && ./c       # and -O2, and gcc
2
```

Boundary: `\r\n` is fine everywhere (the documented RAD Debugger case, docs/tape-path.md:1199). The lone `\r` is
wrong (kept, different program) after a `//` comment (the comment runs on to the next `\n`), after `#define NAME
body` and `#define F(a, b) a` (the rest of the physical line joins the body; a used macro then usually leaves on the
syntax, an unused one swallows the code), after an unknown `#pragma`, before a conditional directive in a skipped
group (`#else`/`#elif`/`#endif` after `text<CR>` is not seen: `r1.c`-`r3.c` in robust/c/s), inside a block comment
or between tokens for `__LINE__`. It leaves (so is right) after `#include`, `#if`/`#ifdef`/`#else`/`#endif` in live
code ("tokens after a directive"), `#undef`, `#line`, `#error`, `#pragma once`/`weak`/`GCC diagnostic`, `#` alone, and a
`\`+`\r` splice. A wrong accept from the same cause: `#define T S(a<CR> b)` then a use (clang: `b)` at file scope is
an error), `#if 0` / `"s"<CR>#else` / `int x = "a";` / `#endif` (clang: the `int x = "a"` is live and refused).
Found by the skipped-group fuzzer (`robust/sfz.py skip`); no issue found for "tape carriage return".

## R10. MISCOMPILE: in a skipped group, a conditional directive with a comment between `#` and its name is not seen

Repro: `findings/robust/skipped-comment-after-hash.c` (silent under clang)

```c
#include <stdio.h>
int main(void)
{
    int r = 1;
#if 0
#/* never */else
    r = 2;
#endif
    printf("%d\n", r);
    return 0;
}
```

```
$ B -c skipped-comment-after-hash.c -o t.o && clang t.o -o t && ./t
1
$ B -c --no-tape skipped-comment-after-hash.c -o n.o && clang n.o -o n && ./n
2
$ clang -O0 ... && ./c     # 2; -O2: 2; gcc: 2
```

Siblings (all kept by the path): `#/**/elif 1`, `# /* */ else`, `#/*<newline>*/else` (the comment spans lines),
`/**/#/**/else/**/`; and as a wrong accept `findings/robust/skipped-comment-endif.c`:

```c
#if 0
#/* */endif
garbage here
#endif
```

(tape: exit 0, kept; `--no-tape` and clang: "unknown type name 'garbage'", "#endif without #if".) Right already:
a comment before the `#` (`/**/#else`), a comment after the name (`#else/**/`), a splice after `#` (leaves: "a line
splice inside a token"), and the same directives in a group that is read (leave: "a directive the front doesn't
take"). A nested `#/**/if 1` ... `#endif` inside the skipped group leaves by luck ("an #endif without its
conditional").

Cause: `front_skip_scan`, c_tape_front.c:9495-9501: after the `#` it steps over `front_is_blank` bytes only and
calls `front_directive_name` only when the next byte is `i`, `e` or `\`; a `/` there makes the line
`FRONT_DIRECTIVE_NULL`, i.e. no conditional.

## R11. MISCOMPILE: in a skipped group, a NUL byte before a directive's `#` (or after it) hides the directive

Repro: `findings/robust/skipped-nul-before-hash.c` (`#if 0` / `\0#else` / `r = 2;` / `#endif`; silent under clang,
which ignores a NUL in a skipped group as white space; a NUL in a group that is read makes the path leave: "a
character the front doesn't take")

```
tape: 1        --no-tape: 2        clang -O0: 2        clang -O2: 2
```

Siblings kept: ` \0 #else`, `#\0endif` followed by a second `#endif` (wrong accept: `--no-tape` says "#endif
without #if"), `\0#elif 1#` (wrong accept: "token is not a valid binary operator in a preprocessor subexpression").
Form feed, vertical tab and `\r\n` before the `#` are read right. Cause: the same scan's `blank` mask (space and
`\t`..`\r`) has no NUL, so the `#` after it is not its line's first token.

## R12. CONTRACT: `_Static_assert(1,);` (a comma and no message) is kept

Repro: `findings/robust/static-assert-empty-message.c` (file scope, block scope and inside a struct)

```
$ B -c static-assert-empty-message.c -o u.o; echo $?
0
$ B -c --no-tape static-assert-empty-message.c -o u.o; echo $?
...:1:18: error: expected string literal for diagnostic message in static_assert   (three of them)
1
```

Leaves correctly: `_Static_assert(1,,)`, `(1,"x",)`, `(1,1)`, `(1,x)`, `(1,("x"))`, `(,"x")`, `(0,)` (fails first).

## R13. CONTRACT: an assignment in a constant initializer (`int w; int v = w = 3;`) is kept

Repro: `findings/robust/assignment-in-constant-initializer.c`

```c
int w;
int v = w = 3;
int *p = p = 0;
int f(void) { static int s = s = 3; return s; }
```

```
$ B -c assignment-in-constant-initializer.c -o u.o; echo $?
0
$ B -c --no-tape assignment-in-constant-initializer.c -o u.o; echo $?
...:2:9: error: initializer element is not a compile-time constant     (and lines 3, 4)
1
```

Boundary: kept when the assignment's right side is a constant: `v = v = 3`, `v = (v = 3)`, `v = -(v = 3)`,
`int v[2] = {v[0] = 1}`. Leaves correctly: `v = v`, `v = v + 1`, `v = v += 1`, `v = v++`, `v = (v, 3)` ("a comma
operator in a constant initializer"). Found from `#define PICK(a,b) a` / `int value = value = PICK(__LINE__,);`.

## R14. HANG: a named FIFO as the input file blocks the tape path forever (`--no-tape` and clang compile it)

Repro: `findings/robust/fifo-input-hang.sh`

```
$ mkfifo t.c
$ (printf 'int x;\n' > t.c &); timeout 5 B -c --no-tape t.c -o n.o; echo $?
0
$ (printf 'int x;\n' > t.c &); timeout 5 B -c t.c -o t.o; echo $?
124                                   # still blocked when timeout kills it; without timeout it never returns
$ (printf 'int x;\n' > t.c &); clang -c t.c -o c.o; echo $?
0
```

strace: the driver opens the FIFO and reads it to its end (`openat("t.c", O_RDONLY|O_NOCTTY|O_CLOEXEC)`, `read` = 7,
`read` = 0), then the tape path opens the path a second time and blocks, the writer being gone:

```
#0  open64 ()
#1  tape_front_open (...) at src/buster/compiler/c_tape_front.c:18916
#2  c_tape_compile (...) at src/buster/compiler/c_tape.c:935
#3  check_driver_command (...) at src/buster/compiler/c_checker_driver.c:20067
```

c_tape_front.c:18916 is `open(request->input_path, O_RDONLY | O_CLOEXEC)`; the `S_ISREG` test that would make the
path leave comes after it (line 18920), and an `open` of a FIFO without `O_NONBLOCK` waits for a writer. Not affected:
`-` (standard input's text is handed over), `/dev/stdin`, bash's `<(...)` (`/dev/fd/N`: the second `open` of a pipe
that is still open returns, `fstat` says not regular, the path leaves and the driver's copy is compiled), a
directory, `/dev/null`.

---

## R15. CRASH (SIGSEGV on valid code): an over-aligned local `int`/`long` converted to `float`/`double`

Repro: `findings/robust/crash-overaligned-int-to-double.c`

```c
double f(void) { _Alignas(32) int a = 3; return a; }
```

```
$ B -c crash-overaligned-int-to-double.c -o x.o; echo $?
Segmentation fault
139
$ B -c --no-tape crash-overaligned-int-to-double.c -o x.o; echo $?     # 0, silent; clang: 0, silent
```

Second way in, no attribute needed: `findings/robust/crash-spilled-int-to-double.c`

```c
int a;
double d;
double f(void) { return a+(a+(a+(a+(a+(a+(a+(a+d))))))); }
```

(eight pending operands that are non-static file-scope `int`s or `long`s, then a `float`/`double`: SIGSEGV, exit 139;
seven are fine. Found by `robust/rtlim.py rnest_mixed 9`: `a[0]+(d[1]+(a[2]+(d[3]+...)))`.)

Backtrace (release, gdb; the ASan build `compiler-asan` reports the same frames, "SEGV on unknown address ... WRITE"):

```
#0  tape_object_reloc (sym=<optimized out>, addend=-4, type=2) at c_tape_elf.c:361     compiled->syms[sym].flags |= ...
#1  tape_x_global (...) at c_tape_x86.c:1435
    (tape_x_rm_other c_tape_x86.c:1487, tape_x_rm c_tape_x86.c:1508, inlined)
#2  tape_cc_convert_float (v=..., to=12) at c_tape_values.c:2309
#3  tape_cc_convert_narrow (...) at c_tape_values.c:2481
#4  tape_cc_convert (...) at c_tape_values.c:2507
#5  tape_cc_return_value (...) at c_tape_cc.c:9515          (tape_cc_binary_float c_tape_values.c:2913 in the second repro)
```

In frame 2, `*v = {type = 3584, kind = 5 (TAPE_VALUE_IND_SLOT), disp = 0, sym = 4294967288}`: the operand is "the
object at [[rbp + sym] + disp]", an indirect operand whose address lives in a frame slot (an over-aligned local's
binding, `tape_cc_overaligned_local`; or an IND operand whose register a later operand took, c_tape_x86.c:1844), and
`sym` is that slot's offset, -8.

Cause: `tape_cc_convert_float`, c_tape_values.c:2307-2310. For a signed 32- or 64-bit integer in memory it emits
`cvtsi2sd xmm, m` straight from the operand, `tape_x_rm(cc, 0x2a | ..., x, v, 0)`, without `tape_cc_ready(cc, v)`
(c_tape_values.c:1074, which reloads an IND_SLOT's address into a register). `tape_x_rm` takes every kind that is not
LOCAL or IND for a GLOBAL (c_tape_x86.c:1498), so the slot's offset is used as a symbol index: `compiled->syms[-8]`
is written (an out-of-bounds write, the crash), and a relocation against that "symbol" would be emitted.

Boundary (each line is `double f(void) { _Alignas(32) T a = 3; ... }` unless shown): crashes for `int`, `long`,
`long long`, `enum`; for `float` and `double` results and operands (`return a;`, `(double)a`, `a + 0.5`, `d += a`,
`a < 1.5`, `g(a)` with a `double` parameter, `_Complex double`); for alignments 32 and 64 (16 is not over-aligned:
fine); for `__attribute__((aligned(64)))`; for a struct with an `_Alignas(64) int` member (`s.a`). Fine: `unsigned`,
`short`, `char`, `unsigned long` (loaded into a register first, line 2275), `long double` results, an `_Alignas(32)
int a[2]` element, a typedef with `aligned(32)`, static storage, parameters, VLA elements.
`robust/ovr.py` (over-aligned locals x 100 operations x 16 types against clang) is the battery that covers the
neighbours; see R16 on for what else it found.

---

## R16. CRASH (SIGSEGV on valid code): a wide or UTF literal whose prefix is the last token of a front segment

The most frequent crash found: about one in three generated 10 KB sources with two wide strings per function.

Repro (valid, self-contained): `findings/robust/crash-wide-literal-at-segment-end.c`

```c
int printf(const char*, ...);
int main(void) {;;;; ...118 semicolons... ;const int *p = (const int*)L"abc"; printf("%d\n", (int)p[1]); return 0; }
```

```
$ B -c crash-wide-literal-at-segment-end.c -o x.o; echo $?
Segmentation fault                                                     # 139; the same with -w, -Wall, -g, -O2, -std=c89, -std=c23, -fPIC
$ B -c --no-tape crash-wide-literal-at-segment-end.c -o x.o; echo $?   # 0, silent; clang: 0, silent; prints 98
```

Realistic shape: `findings/robust/crash-wide-literal-realistic.c` (3.3 KB: 20 small functions, each with
`const wchar_t *message = code > N ? L"value N is too large" : L"ok";`), exit 139 against 0 for `--no-tape` and
clang. `findings/robust/gen-wide-literal-realistic.py SEED` makes such files with random name lengths and counts the
crashes: 0 of 300 files with 8 functions, 37 of 300 with 20, 116 of 300 with 60 (10 KB), 32 of 60 with 1,500
(250 KB). Shortest input (invalid C): `findings/robust/crash-prefix-at-segment-end-short.c`, ` x` 127 times, then
` L'x'` (259 bytes).

Backtrace (release, gdb; `compiler-asan` reports the same frames, "SEGV on unknown address ... READ"):

```
#0  front_sink_retract (F=..., sink=...) at c_tape_front.c:1524        record->starts &= ~(...)
#1  front_lex_literal (..., q="\"abc\"; ...", line_mode=false) at c_tape_front.c:1567
#2  front_lex_core (..., line_mode=false, budget=128) at c_tape_front.c:3514
#3  front_lex_text_into (..., budget=128) at c_tape_front.c:3761
#4  front_segment (F=..., inside=false) at c_tape_front.c:16445
#5  front_window_fill (F=..., kept=0) at c_tape_front.c:17971
#6  c_tape_compile (...) at c_tape.c:955
```

Cause: a lexer call ends at the first 64-byte block's end where the sink holds its budget of tokens
(`count >= budget`, c_tape_front.c:3230; 128 tokens for a small unit, `BUSTER_FRONT_SEGMENT_TOKENS` 2,048 for a
large one), after settling a word that straddles the block. When the next byte is the quote of a literal whose
prefix (`L`, `u`, `U`, `u8`) ended that call, the next segment's call starts at the quote with an empty sink (the
direct sink of c_tape_front.c:16433 has `.count = 0, .record_count = 0`). `front_lex_literal` looks back in the file
(`q > cursor->start`, line 1543, the file's start, not the segment's), finds the prefix and calls
`front_sink_retract` (line 1567) to take back "the identifier the block lexed": `sink->count -= 1` wraps to
4294967295 and `sink->records + (sink->record_count - 1u)` is read and written 4 billion records away. The prefix
itself was already delivered to the tape as an identifier by the previous segment.

Boundary (`robust/c/seg/gen.py`, saved as `findings/robust/gen-prefix-literal-sweep.py`: the repro's shape with 0 to
299 semicolons, compiled both ways, linked and run): exactly the one count (two for `u8`, whose two bytes may
straddle the block) that puts the quote at byte 192, the end of the block in which the 128th token lies, crashes, for
each of `u8"abc"`, `L'x'`, `L"abc"`, `U"abc"`, `u"abc"`, `U'x'`; all 2,093 other files compile and run the same as
`--no-tape`. A plain literal there is fine (`"a" u8"bc"` with the plain one at the boundary too).

---

## R17. CRASH (SIGSEGV on invalid input): a compound assignment to a negative constant, `-1 += 1`

Repro: `findings/robust/crash-compound-assign-negative-constant.c`

```c
void f(void) { -1 += 1; }
```

```
$ B -c crash-compound-assign-negative-constant.c -o x.o; echo $?
Segmentation fault                                              # 139
$ B -c --no-tape crash-compound-assign-negative-constant.c -o x.o; echo $?
crash-compound-assign-negative-constant.c:1:19: error: expression is not assignable
1
```

Also crash: `~0 |= 1`, `-1.0 += 1`, `-1L *= 2`, `1-2 += 1`, `(char)-1 += 1`, `enum E { A = -1 }; ... A += 1`,
`-2147483648 += 1`, `x = -1 <<= 1` (how the fuzzer found it: `int f(int x){x=-1<<=1<<=`). Leave correctly (the full
pipeline's error, exit 1): a positive constant (`255 += 1`), `0 += 1`, `-1 = 1`, `(-1)++`, `-1 %= 1`, a file-scope
`int x = (-1 += 1);`, the same inside `sizeof`.

Backtrace (gdb; ASan: "SEGV on unknown address", the same frames):

```
#0  tape_object_reloc (sym=4294967295, ...) at c_tape_elf.c:361      compiled->syms[sym].flags |= ...
#1  tape_x_global (...) at c_tape_x86.c:1435
#2  tape_x_rm_other (...) at c_tape_x86.c:1487
#3  tape_x_rm (...) at c_tape_x86.c:1508
#4  tape_cc_load_copy (...) at c_tape_expr.c:419        tape_x_rm(cc, tape_x_load_ops[cls], reg, place, 0)
#5  tape_cc_compound (...) at c_tape_expr.c:680
#6  tape_cc_assign (...) at c_tape_expr.c:717
#7  tape_cc_reduce (...) at c_tape_expr.c:5405
```

In frame 4, `*place = {type = 3584, kind = 1 (TAPE_VALUE_IMM), imm = -1}`. Cause: `tape_cc_assign` passes the left
operand to `tape_cc_compound` without refusing a place that is not an object; an immediate whose value does not fit
whatever test lets positive constants leave reaches `tape_cc_load_copy`, and `tape_x_rm` takes every kind that is not
LOCAL or IND for a GLOBAL (c_tape_x86.c:1498): the immediate's low 32 bits, 0xFFFFFFFF, are used as a symbol index
and `compiled->syms[4294967295]` is written. The same last three frames as R15: an out-of-bounds write.

---

## R18. CRASH (SIGSEGV on invalid input): under `#pragma STDC FENV_ACCESS ON`, `__builtin_constant_p(1.0/)`

Repro: `findings/robust/crash-fenv-constant-p-missing-operand.c`

```c
#pragma STDC FENV_ACCESS ON
int f(void) { return __builtin_constant_p(1.0/); }
```

```
$ B -c crash-fenv-constant-p-missing-operand.c -o x.o; echo $?
Segmentation fault                                              # 139
$ B -c --no-tape crash-fenv-constant-p-missing-operand.c -o x.o; echo $?
crash-fenv-constant-p-missing-operand.c:2:47: error: expected expression
1
```

Also crash: `1.0+`, `1.0f*`, `x/` (a `double` parameter), `1.0<`, `1.0/,` as the argument; `#pragma
float_control(except, on)` in place of the STDC pragma; the pragma inside the function. Leave correctly: without the
pragma; `1/` (integers); `1.0L/`; `__builtin_expect(1.0/, 1)`; `(1.0/)` in parentheses; a plain `return 1.0/;`.

Backtrace:

```
#0  tape_object_reloc (...) at c_tape_elf.c:361
#1  tape_x_global (...) at c_tape_x86.c:1435
    (tape_x_rm_other c_tape_x86.c:1487, tape_x_rm c_tape_x86.c:1508)
#2  tape_cc_convert_float (...) at c_tape_values.c:2309
#3  tape_cc_convert_narrow (...) at c_tape_values.c:2481
#4  tape_cc_convert (...) at c_tape_values.c:2507
#5  tape_cc_binary_float (...) at c_tape_values.c:2913
#6  tape_cc_reduce (...) at c_tape_expr.c:5394
#7  tape_cc_expr (...) at c_tape_expr.c:7989
#8  tape_cc_return_value (...) at c_tape_cc.c:9385
```

A binary floating operator is reduced with no right operand when `)` of `__builtin_constant_p(` follows it and the
unit's floating arithmetic is not folded (the pragma): `tape_cc_binary_float` converts whatever the value stack holds
below, and `tape_cc_convert_float`/`tape_x_rm` use it as a global (the same end as R15 and R17).

---

## R19. BOTH PATHS CRASH (SIGFPE, full pipeline's code): `-std=c89` and a parameter declared `inline x`

Not a tape bug (the tape path leaves and the full pipeline dies), recorded because the compiler dies by a signal.

Repro: `findings/robust/full-pipeline-sigfpe-c89-inline-parameter.c`

```c
void f(inline x);
```

```
$ B -c -std=c89 full-pipeline-sigfpe-c89-inline-parameter.c -o x.o; echo $?
Floating point exception                                         # 136, with and without --no-tape; -std=c90 too
```

Exit 1 with a diagnostic for: no `-std`, `-std=gnu89`, `int f(inline);`, `restrict x`, `typeof x`, `asm x`, `inlin
int x`. `int f(int a, inline b);` crashes too. Backtrace:

```
#0  check_typo_search (..., token=17, name=33, mode=CHECK_TYPO_TYPE) at c_check_typo.c     (a division by zero)
#1  check_typo_parameter (reader=..., token=17, name=33, fixit=false) at c_check_typo.c:1146
#2  check_input_specifiers (...)
#3  check_input_declarator_step (...) at c_check_input.c:10485
#4  check_input_declarator (...)
#5  check_input_declaration (reader=..., first=0) at c_check_input.c:14371
```

## R20. BOTH PATHS CRASH (SIGSEGV, full pipeline's code): `_Generic` arms with shifts, the second function unterminated

Not a tape bug either. Repro: `findings/robust/full-pipeline-segv-generic-shift.c` (91 bytes, reduced by
`robust/red.py` from a mutant of tests/driver/warnings/shift-count/unselected-static-selection-arms...):

```c
int f(int x){_Generic(x,int:40,default:-1<<2);}int g(int x){_Generic(x,long:1<<41,short:x);
```

```
$ B -c full-pipeline-segv-generic-shift.c -o x.o; echo $?        # Segmentation fault, 139, with and without --no-tape
```

Backtrace:

```
#0  check_common_shift_unreached (...)            c_check_common.c (inlined)
#1  check_common_graph_warnings (...)
#2  check_driver_common_warnings (...)
#3  check_driver_rejected_read (...)
#4  check_driver_rejected_common (...)
#5  check_driver_unit (...)
#6  check_driver_one_unit (run=...) at c_checker_driver.c:17874
```

(the warnings pass over a rejected unit: the shift-count warning for an unselected `_Generic` arm reads past what the
unterminated second function has.)

---

## R21. CONTRACT: `_Atomic( )void *p;` (empty parentheses after `_Atomic`, a pointer declarator after) is kept

Repro: `findings/robust/atomic-empty-parens.c`

```
$ B -c atomic-empty-parens.c -o x.o; echo $?             # 0, silent, kept
$ B -c --no-tape atomic-empty-parens.c -o x.o; echo $?
atomic-empty-parens.c:1:10: error: expected a type
1                                                        # clang: the same error
```

Kept too: `_Atomic( )int *p;`, in a block, as a parameter (`void f(_Atomic( )void*p);`), as a member, in
`sizeof(_Atomic( )void*)`. Leave correctly: `_Atomic( )int p;`, `_Atomic( ) void p;`, `_Atomic()struct S *p;`,
`typeof( )void*p;`, `_Alignas( )void*p;`. Found by the mutation fuzzer from tests/tape/specifiers/atomic-void.c.

## R22. CONTRACT: `#if defined(A E)` is kept when `E` is a macro that expands to nothing

Repro: `findings/robust/defined-with-empty-macro-after-name.c`

```c
#define E
#if defined(A E)
#endif
int x;
```

```
$ B -c defined-with-empty-macro-after-name.c -o x.o; echo $?             # 0, silent, kept
$ B -c --no-tape defined-with-empty-macro-after-name.c -o x.o; echo $?
defined-with-empty-macro-after-name.c:2:5: error: macro name missing or malformed after 'defined'
1                               # clang and gcc: error: missing ')' after 'defined'
```

Kept too: `defined(A E E E)`, `#define E /* */`, `#define E()` with `defined(A E())`, and the fuzzer's original
`#define ID(x) x` / `#define X` / `#if defined(ID X)`. Leave correctly: `defined(E A)`, `defined E A`, `defined(A E)`
with a `#error` in either group, `defined(A 1)`, `__has_builtin(__builtin_trap E)`, `__has_include(<stddef.h> E)`.
(`#if defined A E` and `#if defined(A) E` are valid: E expands to nothing outside the operator.)

---

## R23. MISCOMPILE: a frame of 2 GiB or more is kept; its size and its `rbp` displacements wrap in 32 bits

Run with a stack that can hold the frame (`ulimit -s unlimited`; only the touched pages are used).

Repro 1 (valid for clang, `--no-tape` and the tape path): `findings/robust/frame-2gib-one-local.c`

```c
int printf(const char *, ...);
__attribute__((noinline)) int g(char *a, unsigned long n) { volatile long pad[4] = { 1, 2, 3, 4 }; return a[0] + a[n - 1] + a[n - 2] + (int)pad[3]; }
__attribute__((noinline)) int f(void) { char a[2147483632UL]; a[0] = 1; a[sizeof a - 1] = 2; a[sizeof a - 2] = 3; int r = g(a, sizeof a); return r * 100 + a[sizeof a - 1] * 10 + a[sizeof a - 2]; }
int main(void) { printf("%d\n", f()); return 0; }
```

```
$ ulimit -s unlimited
$ B -c frame-2gib-one-local.c -o t.o && cc t.o -o t && ./t             # kept (.comment "buster tape")
Segmentation fault
$ B -c --no-tape frame-2gib-one-local.c -o n.o && cc n.o -o n && ./n   # 1023
$ clang -O0 frame-2gib-one-local.c -o c && ./c                         # 1023
```

The tape's function starts `sub $0xffffffff80000000,%rsp`: the frame (the array, `r`, rounded up) is 0x80000000
bytes, emitted as a sign-extended 32-bit immediate, so the stack pointer moves 2 GiB the wrong way. Boundary for this
file: arrays of up to 2,147,483,616 bytes run right; 2,147,483,617 to 2,147,483,632 crash where `--no-tape` compiles
a working program; 2,147,483,633 to 2,147,483,647 are kept too (exit 0, the program dies) where `--no-tape` says
`unsupported: local objects aligned past 1 GB or larger than INT32_MAX - 15 bytes`. With the array alone in the frame
(`char g(char*); char f(void){char a[2147483647ULL]; a[0]=1; return g(a);}`, `robust/vals/arr_local_2p31m1.c`) the
kept code is `sub $0x0,%rsp` and `movb $1,-0x80000000(%rbp)`: the array lies wholly below the stack pointer and
`call g` overwrites its top.

Repro 2 (several locals, each well under 2 GiB): `findings/robust/frame-over-2gib-two-locals.c`

```c
__attribute__((noinline)) int f(void) { char a[1200000000UL]; char b[1200000000UL]; a[0] = 1; b[0] = 2; ... }
```

```
$ B -c frame-over-2gib-two-locals.c -o t.o && cc t.o -o t && ./t      # kept; Segmentation fault
$ B -c --no-tape frame-over-2gib-two-locals.c -o n.o; echo $?
frame-over-2gib-two-locals.c:3:31: error: internal compiler error: the lowered function breaks a rule of Tier 0's (objects past BUSTER_TIER0_MAX_OBJECT_BYTES) at entry 0
1
$ clang -O0 frame-over-2gib-two-locals.c -o c && ./c                  # 734
```

Kept code: `sub $0x47868c00,%rsp` (2,400,000,000 + 16 mod 2^32), `a` at `-0x47868c00(%rbp)`, `b` at
`+0x70f2e800(%rbp)` (a positive displacement: the caller's frames). Boundary: two arrays of 1,073,741,808 bytes each
run right in all three compilers; from 1,073,741,816 each the tape-compiled program crashes and `--no-tape` prints
the internal compiler error above (the full pipeline's own defect: clang compiles and runs these).

The tape path has no test that the frame's total stays below 2^31 (or it tests each object alone); where it cannot
address the frame it should leave.

---

## Covered with nothing new (so nobody repeats it)

- Mutation fuzzing (`robust/fz.py`, byte/token/line mutations and splices of 7,861 seeds from tests/ and the rt/wa
  corpora, both paths compared on exit status, stderr, signals, time and peak RSS): 40,000 mutants with no flags,
  about 25,000 with random tape-keeping flag sets (-w, -Wall, -g, -std=, -O, -fPIC, -funsigned-char, ...), a few
  thousand under `compiler-asan` (a 14-minute run; its count was not logged). Every tape-only signal reduced to R15-R18; every CONTRACT hit to an entry above, to
  another area's entry (parameter list without a comma: decl.md; -Wunused-comparison in dead code: expr.md 27;
  `x <<= 8` on a char: expr.md 33) or to the already-known `struct S {...} struct T {...} x;`. No hang, no tape-only
  memory blow-up. ASan reported nothing that the release build does not also crash on.
- `robust/sfz.py skip` (skipped-group fuzz: R1, R9-R11) and `live` 6,000 (one hit, R16; one R9).
- `robust/lim.py`: about 195 nesting/count/size generators at N = 10 ... 100,000 (and a partial sweep around powers
  of two up to 65,536): no tape-only crash or hang; the tape path leaves deep nesting cleanly. Slow in BOTH paths (the
  full pipeline's cost after the tape left quickly; 20 s timeouts at N = 10,000-100,000): nested conditional
  operators, nested anonymous structs/unions, nested `_Alignof`/compound literals, `_Generic` in `_Generic`
  (1,000 deep: 8.5 s), long comma and `++` chains. Nested macro arguments are #4369 (known).
- `robust/rtlim.py` (self-checking programs against clang -O0, run): 29 generators swept around every power of two
  to 4,097 (operand nesting, arguments, nested calls, conditional chains, locals, members, struct depth, initializer
  nesting, switches): the same output as clang wherever kept; only R15's `rnest_mixed`. The sweep was stopped
  before its last generators.
- `robust/ovr.py` (over-aligned locals, 100 operations x 12 x 7 types against clang): 3,925 same, 906 left, 168
  crashes, all R15's (a signed `int`/`long`/enum converted to `float`/`double`).
- `robust/vals/` (1,550 size/value probes: array bounds 2^31-1 ... 2^64-1, bit-field widths, alignments, shift
  counts, enumerator limits, integer literal boundaries x suffixes, `#line` values, vector sizes, VLAs): 1,529 agree;
  the rest are R23 and expr.md 33.
- Odd inputs: empty, white space only, a lone `#`, a lone backslash, unterminated comment/string/character
  constant/`#if`/`#define`/`#include` at EOF, NUL and 0xFF bytes, BOM, UTF-16 LE/BE, CRLF, ctrl-Z, an ELF file,
  100 KB of random bytes, a directory, /dev/null, a missing file, `-`, /dev/stdin, a `<(...)` pipe: both paths agree
  (R9, R11 and R14 are the exceptions). `#if` chains to 1,000,000 lines are fine.

Not done: N = 1,000,000 for the lim.py generators; a 1 MiB identifier, 1-100 MiB string literals, a 1 GiB file, a
1 GiB `#include`, 100,000 `#include` lines, include depth past 200, `__COUNTER__` 1,000,000 times; `sfz.py trunc`;
a long ASan campaign (the one run was stopped after 14 minutes).
