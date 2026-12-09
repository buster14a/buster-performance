# Issue groups for the tape bug hunt: key, title, summary, sections (file, heading prefix).
G = []


def g(key, title, summary, *sections):
    G.append({"key": key, "title": title, "summary": summary, "sections": sections})


# ---- crashes
g("crash-int-to-float",
  "Tape path: SIGSEGV on valid code when a signed int/long memory operand behind a register is converted to float/double",
  "The compiler dies (exit 139) on valid code such as `double f(double d, int *n) { return *n * sin(d); }` or "
  "`double f(void) { _Alignas(32) int a = 3; return a; }`. `tape_cc_convert_float`'s int-to-float branch gives "
  "`tape_x_rm` a `TAPE_VALUE_IND_SLOT` operand it never made ready; `tape_x_rm` takes it for a global and "
  "`tape_object_reloc` writes `compiled->syms[garbage]`. Found three ways: generated programs, the over-aligned "
  "locals sweep, and csmith (seed 40077 with `--float`).",
  ("codegen.md", "## 1."), ("robust.md", "## R15."))
g("crash-literal-prefix",
  "Tape front: SIGSEGV on valid code when a wide/UTF literal's prefix (L, u, U, u8) is the last token of a front segment",
  "The most frequent crash of the hunt: about one in three generated 10 KB sources with two wide strings a function. "
  "`front_lex_literal` retracts the prefix identifier from a sink that is empty at a segment's start, so "
  "`sink->count -= 1` wraps and `records[-1]` is written.",
  ("robust.md", "## R16."))
g("crash-invalid-operand",
  "Tape path: SIGSEGV on invalid input (`-1 += 1`; `__builtin_constant_p(1.0/)` under FENV_ACCESS): a value that is no place reaches tape_x_rm",
  "Two invalid inputs kill the compiler where the full pipeline prints its error. Both end, like the int-to-float "
  "crash, in `tape_x_rm` taking every kind that is not LOCAL or IND for a GLOBAL and `tape_object_reloc` writing "
  "`compiled->syms[sym]` out of bounds; the entries differ.",
  ("robust.md", "## R17."), ("robust.md", "## R18."))

# ---- miscompiles: generated code
g("i128-spill",
  "Tape path miscompile: a value cast to (unsigned) __int128 and spilled before its use reads 8 bytes of garbage as its high half",
  "`(unsigned __int128)x + f()` (also `<<`, `*`, `<`, and a call in a later argument) is wrong at run time: the "
  "widened register is spilled as 8 bytes and read back as 16.",
  ("codegen.md", "## 2."))
g("bitfield-load64",
  "Tape path miscompile: a signed bit-field in an 8-byte storage unit, converted to unsigned int and widened, keeps its sign's copies in bits 32-63",
  "`struct { unsigned long pre : 1; int m : 32; }` with `m = -5`: `(unsigned long)(unsigned)b.m` is "
  "`0xfffffffffffffffb` where clang gives `0xfffffffb`.",
  ("codegen.md", "## 3."))
g("bitfield-store-int",
  "Tape path miscompile: a floating, long double or 128-bit value stored to a bit-field is converted to int first",
  "Assignment, compound assignment and initialization of a bit-field from a floating or 128-bit value go through "
  "`int`, so wide bit-fields and unsigned ones get other values than clang's.",
  ("codegen.md", "## 5."))
g("typeof-rvalue",
  "Tape path miscompile: __typeof__ of an rvalue keeps the operand's qualifiers, so _Generic picks another association",
  "`__typeof__` of an rvalue (unary minus of a floating or 128-bit value, a comma, postfix `++`, a cast to a "
  "qualified type, a statement expression) keeps `const`/`volatile`; clang drops them.",
  ("codegen.md", "## 4."))
g("frame-2gib",
  "Tape path miscompile: a frame of 2 GiB or more is kept; its size and rbp displacements wrap in 32 bits",
  "The path keeps functions whose locals total 2 GiB or more and emits `sub $0xffffffff80000000,%rsp` or a positive "
  "`rbp` displacement; it should leave where it cannot address the frame.",
  ("robust.md", "## R23."))
g("member-typedef-name",
  "Tape path miscompile: a member declaration that is only a typedef's name (`T;`) becomes an anonymous member",
  "`typedef struct { int a; } T; struct S { T; char c; };` has `sizeof(struct S) == 8` on the path and 1 with "
  "clang, which declares nothing there and warns.",
  ("decl.md", "## A6."))

# ---- several units a command
g("lane-header-replay",
  "Tape lanes miscompile: in `-c a.c b.c` a cached header is replayed for a later unit whose macro state differs",
  "With several files in one command the lane's header cache (#4599) replays a header's recorded result for a later "
  "unit although that unit's macros differ: `#x` and `a##b` results, whole expansions, a header's `#undef`, and "
  "`#ifdef unix`/`linux`. The later unit silently gets the first unit's text: wrong strings and constants, "
  "nondeterministic with default lanes, deterministic with `--lanes 1`. Three shapes with three sites; "
  "`docs/commands/tape.md:195` still says the path keeps no state between compiles.",
  ("pp.md", "## 9."), ("driver.md", "## 10."), ("pp.md", "## 10."), ("pp.md", "## 11."))
g("lane-stale-scratch",
  "Tape lanes miscompile: text the front makes (__LINE__, __COUNTER__, a paste, a stringification) is followed by an earlier unit's stale bytes",
  "In a command of several units a later unit's symbol names and strings pick up bytes an earlier unit left in the "
  "front's scratch: `unique_6` becomes `unique_6irunique_567`, `\"b.c:8\"` becomes `\"b.c:888\"`.",
  ("driver.md", "## 11."))

# ---- the front
g("skipped-group-scan",
  "Tape front: front_skip_scan misses directives and checks in skipped groups (`#/* */else`, a NUL beside `#`, a UCN far from `#`, `#elifdef` before C23)",
  "Four shapes in the skipped-group scan. The first two compile the wrong group (a miscompile); the other two keep a "
  "unit the full pipeline refuses or warns about.",
  ("robust.md", "## R10."), ("robust.md", "## R11."), ("robust.md", "## R1."), ("pp.md", "## 13."))
g("lone-cr",
  "Tape front miscompile: a carriage return with no line feed is white space on the path; clang, gcc and the full pipeline end the line there",
  "A lone CR ends a `//` comment, a `#define`, a `#pragma` and a skipped group's directive line for clang, gcc and "
  "`--no-tape`, and counts in `__LINE__`; the tape front treats it as a blank, so the same file compiles to another "
  "program. Found twice, by the preprocessor probes and by the fuzzer.",
  ("pp.md", "## 12."), ("robust.md", "## R9."))
g("predefines-paste",
  "Tape front: -D/-U values are pasted into the predefines text (a trailing backslash joins the next definition, a newline injects directives)",
  "`-D` and `-U` arguments are written into the front's predefines text without the driver's checks: the path keeps "
  "units whose macros differ from clang's and the full pipeline's, and redefinition warnings are lost.",
  ("pp.md", "## 8."))
g("front-diagnostics",
  "Tape front: preprocessor diagnostics the path doesn't give (`#pragma GCC system_header` in the main file, builtin macros redefined, `defined(A E)`, ...)",
  "Units the tape front keeps where the full pipeline (and clang) print an error or a default warning. "
  "`#pragma GCC system_header` in the main file is the widest: it then silences every warning of the unit.",
  ("pp.md", "## 4."), ("pp.md", "## 2."), ("pp.md", "## 3."), ("robust.md", "## R22."), ("robust.md", "## R7."),
  ("pp.md", "## 7."), ("pp.md", "## 14."))
g("poison",
  "Tape front: a name poisoned through _Pragma(\"GCC poison ...\") or made by ## is not refused",
  "`#pragma GCC poison` is honoured for the directive form only: a `_Pragma` operator's poison is ignored, and a "
  "poisoned name pasted together by `##` is used. clang and the full pipeline refuse both.",
  ("pp.md", "## 5."), ("pp.md", "## 6."))
g("non-utf8-literal",
  "Tape path: a narrow string or character literal with bytes that are not UTF-8 is kept (the full pipeline refuses, clang warns)",
  "",
  ("pp.md", "## 1."))

# ---- ABI and object file
g("abi-empty-struct",
  "Tape path ABI: an empty struct is classified MEMORY (a hidden result pointer; a small record with an empty member passed in memory)",
  "A function returning an empty struct gets a hidden result pointer, and a record of 16 bytes or fewer with an "
  "empty-struct member is passed and returned in memory. clang, gcc and the full pipeline use registers (or "
  "nothing), so calls across objects disagree.",
  ("abi.md", "## 1."), ("abi.md", "## 2."))
g("abi-flexible-array",
  "Tape path ABI: a struct with a flexible array member is passed in registers; clang and the full pipeline pass it in memory",
  "", ("abi.md", "## 3."))
g("abi-packed-zero-width",
  "Tape path layout: a zero-width bit-field in a packed struct doesn't align the next member",
  "", ("abi.md", "## 4."))
g("abi-packed-inner",
  "Tape path ABI: a record holding a packed inner record whose members land off their alignment goes in registers (clang, gcc, full pipeline: memory)",
  "", ("abi.md", "## 5."))
g("abi-unnamed-bitfield-eightbyte",
  "Tape path ABI: a 16-byte record whose first eightbyte is only unnamed bit-field padding is passed in memory",
  "", ("abi.md", "## 12."))
g("flexible-array-symbol-size",
  "Tape path object: an object whose flexible array member is initialized gets sizeof(struct) as its symbol size",
  "", ("abi.md", "## 7."))
g("always-inline-undefined",
  "Tape path: a call of an always_inline C99 inline definition stays an undefined reference (the link fails)",
  "", ("abi.md", "## 8."))
g("fexceptions-cleanup",
  "-fexceptions: __attribute__((cleanup)) gets no landing pad, so the cleanup is skipped when the frame is unwound (both paths)",
  "Not the tape path's alone: both paths accept `-fexceptions`, predefine `__EXCEPTIONS` and emit unwind tables, "
  "but no LSDA; a cleanup does not run on `pthread_exit`, cancellation or a C++ throw through the frame, and glibc's "
  "`pthread_cleanup_push` switches to its cleanup-attribute form under `__EXCEPTIONS`.",
  ("driver.md", "## 1."))
g("tls-initial-exec-pic",
  "Tape path: thread-locals use the initial-exec model under -fPIC",
  "", ("abi.md", "## 9."))
g("weak-after-tentative",
  "Tape path: `int a; weak extern int a;` emits a WEAK symbol; a link clang refuses succeeds",
  "", ("abi.md", "## 13."))

# ---- hangs
g("fifo-hang",
  "Tape front hang: a FIFO as the input file or as an include candidate blocks a plain -c forever",
  "The front opens the file before it tests that it is regular; `--no-tape` and clang compile a FIFO input. Found "
  "twice (driver probes, odd-input probes).",
  ("driver.md", "## 3."), ("robust.md", "## R14."))
g("unalias-quadratic",
  "Tape front: front_unalias walks every macro for each #define of an aliased name (quadratic: 16 s against 0.07 s)",
  "", ("robust.md", "## R8."))

# ---- errors accepted: declarations
g("two-tag-specifiers",
  "Tape path wrong accept: a second tag specifier after a tag or typedef name (`struct S {...} struct T {...} x;`)",
  "`tape_cc_spec_type` refuses a second type specifier only through `BUSTER_TAPE_SPEC_REPEAT`, which the record and "
  "enum paths never set. Found by the first battery and again, with more shapes, by the declarations probes.",
  ("me.md", "## 1."), ("decl.md", "## A8."))
g("parameter-lists",
  "Tape path wrong accept: parameter lists without a comma, `...` that is not last, bad `[static]` forms",
  "The declarator's parameter loop takes what clang and the full pipeline refuse with a syntax error.",
  ("decl.md", "## A1."), ("decl.md", "## A2."), ("decl.md", "## A3."))
g("member-declarators",
  "Tape path wrong accept: member declarators with no name (`int a, ;`, `int a,,b;`, `int *;`) and members with no type specifier (`const a;`)",
  "",
  ("decl.md", "## A4."), ("robust.md", "## R4."), ("decl.md", "## A5."), ("robust.md", "## R6."))
g("list-separators",
  "Tape path wrong accept: empty or unseparated list elements (`{ 1 2 }`, `{,}`, attribute lists without commas, `_Generic(1, :0)`, `_Static_assert(1,);`)",
  "Lists whose elements lack a comma, or have one too many, compile.",
  ("decl.md", "## A11."), ("robust.md", "## R3."), ("decl.md", "## A12."), ("robust.md", "## R5."),
  ("robust.md", "## R12."))
g("declaration-positions",
  "Tape path wrong accept: a function definition after a comma (`int x, f(void) { ... }`) and a declaration as a substatement (`if (x) int y = 7;`)",
  "", ("decl.md", "## A7."), ("decl.md", "## A10."))
g("specifier-checks",
  "Tape path wrong accept: specifier sequences clang refuses (`struct _Alignas(8) S`, `_Atomic( )void *p`, a storage class in a type name, `void _Complex`)",
  "",
  ("decl.md", "## A9."), ("robust.md", "## R21."), ("decl.md", "## C4."), ("decl.md", "## C6."),
  ("decl.md", "## E1."), ("decl.md", "## E2."))
g("asm-labels",
  "Tape path wrong accept: asm labels on parameters and members, two on one declarator, conflicting ones on redeclarations, unknown register names",
  "", ("decl.md", "## A13."), ("decl.md", "## B4."), ("decl.md", "## E3."))
g("block-redeclarations",
  "Tape path wrong accept: block-scope redeclarations (a typedef with another type, a name as another kind, `struct S;` not hiding the outer tag)",
  "", ("decl.md", "## B1."), ("decl.md", "## B2."), ("decl.md", "## B3."))
g("constant-expressions",
  "Tape path wrong accept: pointer-typed constants where an integer constant expression is required, and assignments inside constant expressions",
  "", ("decl.md", "## C1."), ("decl.md", "## C2."), ("robust.md", "## R13."))
g("string-literal-kinds",
  "Tape path wrong accept: a wide string literal initializing a char array, and `u8\"...\"` read as a string before C11",
  "#4591 (C23's `u8` literals typed as `char`) is the known sibling; its new consequence is recorded last.",
  ("decl.md", "## C3."), ("decl.md", "## D1."), ("decl.md", "## D2."))
g("keywords",
  "Tape path wrong accept: C23 keywords (true, false, nullptr, constexpr, thread_local, typeof_unqual) and 20 of clang's extension keywords are taken as identifiers",
  "", ("decl.md", "## D3."), ("decl.md", "## D4."))
g("attribute-diagnostics",
  "Tape path: attribute diagnostics the path doesn't give (arguments on attributes that take none, mode, alias, format indices, misplaced attributes)",
  "Seven groups of attribute errors and default warnings the full pipeline gives and the path keeps quiet about.",
  ("decl.md", "## E4."), ("decl.md", "## E5."), ("decl.md", "## E6."), ("decl.md", "## E7."), ("decl.md", "## E8."),
  ("decl.md", "## E9."), ("decl.md", "## E10."))
g("nodebug-static-body",
  "Tape path wrong accept: the body of a static nodebug function nothing refers to is never checked",
  "", ("robust.md", "## R2."))

# ---- errors accepted: expressions
g("lvalues",
  "Tape path wrong accept: results that are not lvalues are assigned and addressed (`++a = 5`, `(a = b) = 7`, `({ y; }) = 9`, `va_arg(ap, int) = 1`)",
  "The path takes the result of prefix `++`/`--`, of an assignment, of a statement expression and of `va_arg` as an "
  "lvalue; clang and the full pipeline say `expression is not assignable`. The kept programs run and assign the "
  "object; the file-scope `int *p = &++x;` silently drops the increment.",
  ("expr.md", "## 1."), ("expr.md", "## 2."), ("expr.md", "## 3."), ("expr.md", "## 4."), ("expr.md", "## 5."))
g("operand-types",
  "Tape path wrong accept: operand type checks missing (`1 || s` with a struct, values of incomplete types, casts between record types, function pointer to noreturn pointer)",
  "",
  ("expr.md", "## 6."), ("expr.md", "## 7."), ("expr.md", "## 8."), ("expr.md", "## 9."), ("decl.md", "## C5."))
g("builtin-names",
  "Tape path wrong accept: builtins redeclared or defined, and 40 `__builtin_NAME` clang doesn't have (`__builtin_exit`, `__builtin_isalpha`) compiled as calls of NAME",
  "", ("expr.md", "## 10."), ("expr.md", "## 11."), ("expr.md", "## 12."))
g("volatile-vector-element",
  "Tape path: element access through a volatile vector is kept; the full pipeline refuses it (\"unsupported\")",
  "", ("abi.md", "## 6."))
g("shared-without-pic",
  "Tape path: `compiler x.c -shared -o lib.so` without -fPIC links (the full pipeline and clang + ld fail)",
  "", ("driver.md", "## 5."))

# ---- warnings lost
g("first-tokens-after-include",
  "Tape path: after `#include <string.h>` (and other system headers) the unit's first `&&`, `||` and `(` are taken as a macro's: two default warnings lost",
  "One stale token data slot hides two default warnings in the first tokens of any unit that includes a common "
  "system header.",
  ("expr.md", "## 43."))
g("format-checks",
  "Tape path: -Wformat gaps (`%hhd` with a short, `%lc` with _Bool, long bit-fields, a format behind a cast or a constant conditional, `%n` with a pointer to const)",
  "",
  ("expr.md", "## 16."), ("expr.md", "## 17."), ("expr.md", "## 18."), ("expr.md", "## 19."), ("expr.md", "## 20."),
  ("expr.md", "## 21."), ("me.md", "## 7."))
g("int-float-constant",
  "Tape path: -Wimplicit-const-int-float-conversion is not checked at the usual arithmetic conversions (`d < 9223372036854775807`, `x + 16777217`)",
  "`tape_cc_conversion_check` has no call at binary operators, compound assignments, conditional arms or "
  "enumerators. Found twice.",
  ("me.md", "## 4."), ("expr.md", "## 22."))
g("dead-arm-conversions",
  "Tape path: conversion warnings lost in dead conditional arms and logical operands (-Wliteral-conversion, -Wnon-literal-null-conversion)",
  "", ("expr.md", "## 23."), ("expr.md", "## 24."), ("expr.md", "## 25."))
g("unused-results",
  "Tape path: -Wunused-result / -Wunused-value lost in conditional arms, logical operands, unreachable code, `(&g)();`, tagged types and rint",
  "", ("expr.md", "## 26."), ("expr.md", "## 27."), ("expr.md", "## 28."), ("expr.md", "## 29."), ("expr.md", "## 30."))
g("sizeof-string-warnings",
  "Tape path: -Wsizeof-array-div, -Wsizeof-pointer-memaccess, -Wsizeof-pointer-div, -Wstring-plus-char, -Wstring-plus-int and -Wstring-compare forms the path misses",
  "",
  ("expr.md", "## 37."), ("driver.md", "## 18."), ("expr.md", "## 38."), ("expr.md", "## 45."), ("expr.md", "## 39."),
  ("expr.md", "## 42."), ("expr.md", "## 40."))
g("other-default-warnings",
  "Tape path: twelve other default warnings the path misses (-Wvoid-ptr-dereference, -Wempty-body, -Wshift-count-overflow on char/short, self-comparison, -Wreturn-stack-address, ...)",
  "Each entry is a separate check; they share only that the path keeps the unit and the full pipeline warns.",
  ("expr.md", "## 13."), ("expr.md", "## 14."), ("expr.md", "## 15."), ("expr.md", "## 31."), ("expr.md", "## 32."),
  ("expr.md", "## 33."), ("expr.md", "## 34."), ("expr.md", "## 35."), ("expr.md", "## 36."), ("expr.md", "## 41."),
  ("expr.md", "## 44."), ("driver.md", "## 13."))
g("wall-variant",
  "Tape path -Wall variant: -Wuninitialized decided by text order, and -Wint-in-bool-context, -Wchar-subscripts, -Wself-assign, -Wtautological-bitwise-compare forms missed",
  "With `-Wall -Werror` the path writes units the full pipeline refuses.",
  ("driver.md", "## 12."), ("driver.md", "## 14."), ("driver.md", "## 15."), ("driver.md", "## 16."),
  ("driver.md", "## 17."))

# ---- inconsistencies
g("fabs-libm",
  "Tape path: fabs/fabsf/fabsl through <math.h> are library calls; clang -O0 and the full pipeline inline them, so the tape object needs -lm",
  "", ("me.md", "## 2."))
g("w-still-leaves",
  "Tape path coverage: under -w (and -Wno-X) the path still leaves for warnings nothing can print",
  "Not a correctness bug: a coverage gap. It is also why csmith programs mostly leave the path.",
  ("me.md", "## 3."))
g("fde-epilogue",
  "Tape path: FDEs describe the prologue only; at each function's `ret` the CFA rule is still rbp+16",
  "", ("driver.md", "## 2."))
g("output-in-place",
  "Tape path: an existing output file is rewritten in place (same inode), so its other hard links change",
  "", ("driver.md", "## 4."))
g("s-dollar-symbols",
  "Tape path -S: a symbol whose name begins with `$` is printed bare and the text does not assemble",
  "", ("driver.md", "## 6."))
g("object-minor",
  "Tape path: small object-file and driver differences from the full pipeline (-c -v silent, readelf warnings on -g objects, no STT_FILE, const pointers in .data)",
  "", ("driver.md", "## 7."), ("driver.md", "## 8."), ("driver.md", "## 9."), ("abi.md", "## 10."), ("abi.md", "## 11."))

# ---- the full pipeline
g("full-sigfpe-c89-inline",
  "Checker: SIGFPE on `-std=c89` and `void f(inline x);` (check_typo_search divides by zero)",
  "Found by the tape hunt's fuzzer; not a tape bug (the path leaves and the full pipeline dies).",
  ("robust.md", "## R19."))
g("full-segv-generic-shift",
  "Checker: SIGSEGV in check_common_shift_unreached on a rejected unit with _Generic arms that shift",
  "Found by the tape hunt's fuzzer; not a tape bug (the path leaves and the full pipeline dies).",
  ("robust.md", "## R20."))
g("full-tier0-depths",
  "tier0: the conversion to F80 indexes tier0_integer_depths[15] with 16",
  "Found by the tape hunt's sanitizer sweep on a unit the tape path leaves.",
  ("me.md", "## 6."))
g("full-ice-bitfield-int128",
  "Full pipeline: internal compiler error on `bitfield /= int128` and `bitfield %= int128` (the tape path keeps the unit)",
  "", ("codegen.md", "## 6."))
g("full-differs",
  "Full pipeline: shapes where `--no-tape` differs from clang and the tape path agrees with clang (_Generic of a const array, false errors and warnings)",
  "A unit's behaviour or diagnostics change with whichever path compiles it; here the full pipeline is the odd one.",
  ("me.md", "## 5."), ("expr.md", "## 46."), ("expr.md", "## 47."), ("expr.md", "## 48."), ("expr.md", "## 49."),
  ("expr.md", "## 50."), ("decl.md", "## C7."))
g("both-paths",
  "Both paths: accepted or quiet where clang refuses or warns (found by the tape hunt)",
  "Shapes the tape path keeps and `--no-tape` compiles silently, while clang 23.1.8 gives an error or a default "
  "warning. Shared gaps of the checker and the path, recorded briefly by four of the hunt's areas.",
  ("decl.md", "# F."), ("pp.md", "## Both paths silent"), ("expr.md", "## Lower-priority notes"),
  ("driver.md", "## Notes: seen on both paths"), ("driver.md", "## Notes added at the end"))
