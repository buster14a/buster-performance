# Tape path bug hunt, 9 December 2026

A differential hunt for new bugs, wrong accepts and inconsistencies on the compiler's tape path
(`src/buster/compiler/c_tape*.c`) at buster `5edd8062` (main of 9 December 2026). Nothing here is fixed; the issues filed for the findings are listed under "Issues" below.

- Compiler: `BUSTER_TOOLCHAIN=path ./build.sh --config Release` in a cloud container (clang 23.1.8), copied once and
  used for every probe; an AddressSanitizer + UBSan build of the same revision for the crash sweeps. No timings.
- Oracles: clang 23.1.8 (`-O0` and `-O2` must agree before a run-time difference counts), the full pipeline
  (`--no-tape`), gcc 13.3 for ABI interop and preprocessor questions.
- "Kept" means the object's `.comment` says `buster tape` and `BUSTER_TEST_TAPE_BAILS` recorded no reason.
- The contract tested is `docs/commands/tape.md`'s "Strictness (#3820)": a unit the path keeps is one the full pipeline
  compiles silently, and it behaves as clang's `-O0` program does. Leaving is always allowed.

Every finding below was reproduced by hand with the release compiler; the area files give the commands, the outputs
of all three compilers, the boundary (what is kept, what leaves correctly) and the suspected cause with source lines.
Each area searched the open issues before recording a finding; the known ones (#4379, #4519, #4584, #4590, #4591,
#4293, #4507, #4451, #4369, #4373, #4384, #4488, #4530, #4531, #4642) are left out or marked.

| File | Area | Findings |
| --- | --- | --- |
| [findings/codegen.md](findings/codegen.md) | generated code against clang, generated programs | 6 |
| [findings/robust.md](findings/robust.md) | crashes, hangs, fuzzing, limits | 23 |
| [findings/pp.md](findings/pp.md) | the front: macros, directives, several units a command | 14 |
| [findings/driver.md](findings/driver.md) | options, `-g`, `-Wall`, `-S`, several files, output files | 18 |
| [findings/abi.md](findings/abi.md) | layout, calling convention, object file, interop with clang and gcc | 13 |
| [findings/decl.md](findings/decl.md) | declarations, specifiers, attributes, initializers | 37 groups |
| [findings/expr.md](findings/expr.md) | expressions, conversions, default warnings | 50 |
| [findings/me.md](findings/me.md) | the coordinator's own, csmith, sanitizer sweep | 7 |

Reproduction files are in `findings/AREA/`; `harness/th.sh FILE [flags]` prints one verdict line for a file.

## 1. The compiler crashes (SIGSEGV) on the tape path

| # | Input | Where |
| --- | --- | --- |
| codegen 1, robust R15 | valid: `double sin(double); double f(double d, int *n) { return *n * sin(d); }`; `int n; int g(void); double f(void) { return n + (double)g(); }`; an over-aligned local `int` converted to `double`. A signed `int`/`long` in memory behind a register (or a global through the GOT), converted to floating after a spill | `tape_cc_convert_float` (c_tape_values.c:2273-2310) gives `tape_x_rm` a `TAPE_VALUE_IND_SLOT` it never made ready; `tape_x_rm` takes it for a global and `tape_object_reloc` (c_tape_elf.c:361) writes `syms[garbage]`. csmith found it too (seed 40077, `--float`) |
| robust R16 | valid: a wide or UTF literal (`L"abc"`, `u8"x"`, `U'x'`) whose prefix is the last token of a front segment: 37 of 300 generated files with 20 small functions that use `L"..."`, 116 of 300 at 10 KB | `front_lex_literal` (c_tape_front.c:1543-1567) retracts the prefix from an empty sink: `sink->count -= 1` wraps |
| robust R17 | invalid: `void f(void) { -1 += 1; }` (also `~0 |= 1`, `-1.0 += 1`, an enumerator of -1) | `tape_cc_assign` -> `tape_cc_compound` -> `tape_cc_load_copy` (c_tape_expr.c:419) with an immediate as the place |
| robust R18 | invalid: under `#pragma STDC FENV_ACCESS ON`, `__builtin_constant_p(1.0/)` | `tape_cc_binary_float` (c_tape_values.c:2913) reduces an operator with no right operand |

## 2. Wrong code, silently (the unit is kept; the program differs from clang's)

Generated code:

| # | What | Cause |
| --- | --- | --- |
| codegen 2 | `(unsigned __int128)x + f()`: a value of 64 bits or fewer cast to a 128-bit type and spilled before its use reads 8 bytes of garbage as its high half (also `<<`, `*`, `<`, a later argument's call) | `tape_cc_spill_value` (c_tape_x86.c:1822-1852) saves 8 bytes; 128-bit consumers read 16 |
| codegen 3 | a signed bit-field of at most 32 bits in an 8-byte unit (`unsigned long pre : 1; int m : 32;`), converted to `unsigned` and widened, keeps the sign's copies in bits 32-63 | `tape_cc_bitfield_load64` (c_tape_values.c:1978-2016) returns the register marked clean |
| codegen 5 | a floating, long double or 128-bit value stored to a bit-field is converted to `int` first | the assignment's bit-field branch (c_tape_values.c:2746-2757) |
| codegen 4 | `__typeof__` of an rvalue keeps qualifiers; `_Generic(&t, ...)` picks another association | `tape_cc_typeof_value` (c_tape_typeof.c:148-161) |
| robust R23 | a frame of 2 GiB or more is kept: `sub $0xffffffff80000000,%rsp`, displacements wrap | no test of the frame's total |
| decl A6 | `typedef struct { int a; } T; struct S { T; char c; };`: `T;` becomes an anonymous member (sizeof 8, clang 1) | member declaration of a typedef name alone |

Several units in one command (`compiler -c a.c b.c`, the lane's header cache of #4599; nondeterministic with default
lanes, deterministic with `--lanes 1`):

| # | What | Cause |
| --- | --- | --- |
| pp 9, driver 10 | a cached header's `#x` / `a##b` / expansion is replayed for a later unit whose macros differ: wrong strings and constants in the later unit | `front_hrec_*` (c_tape_front.c about 12240-13300) |
| pp 10 | a header's `#undef NAME` is lost for a later unit when the first unit didn't define NAME | `front_undefine` (c_tape_front.c:5848) |
| pp 11 | `#ifdef unix` / `#ifdef linux` in a header replayed as undefined after a unit that undefined it | c_tape_front.c:12286, 12447 |
| driver 11 | text the front makes (`__LINE__`, `__COUNTER__`, a paste, a stringification) is followed by an earlier unit's stale bytes: `unique_6` becomes `unique_6irunique_567`, `"b.c:8"` becomes `"b.c:888"` | `front_scratch` (c_tape_front.c:3954), `front_text_alloc` (:998) |

`docs/commands/tape.md:195` still says the path keeps no state between compiles.

The front, one unit:

| # | What | Cause |
| --- | --- | --- |
| robust R10 | in a skipped group, a directive with a comment between `#` and its name (`#/* */else`, `# /**/ endif`) is not seen: the wrong group is compiled | `front_skip_scan` (c_tape_front.c:9495-9501) |
| robust R11 | in a skipped group, a NUL byte beside a directive's `#` hides the directive | the same scan |
| pp 12, robust R9 | a carriage return with no line feed is white space to the front; clang, gcc and `--no-tape` end the line: `#define`, `//` comments, `#else` and `__LINE__` differ | `front_is_blank` (c_tape_front.c:1188) |
| pp 8 | `-D`/`-U` values are pasted into the predefines text: a trailing backslash joins the next definition, an embedded newline injects directives, redefinition warnings are lost | the predefines text |
| decl D2 (#4591's consequence) | under `-std=c23`, `u8"\xff"[0]` reads -1 (clang 255) | known issue, new consequence |

ABI and object file (against clang and gcc objects, `findings/abi/interop.sh`):

| # | What | Cause |
| --- | --- | --- |
| abi 1 | a function returning an empty struct gets a hidden result pointer | c_tape_types.c:6765 (`size == 0` classed MEMORY) |
| abi 2 | a record of at most 16 bytes with an empty-struct member goes in memory | `tape_cc_abi_merge` (c_tape_types.c:5808) |
| abi 3 | a struct with a flexible array member goes in registers (clang, the full pipeline: memory) | clang's rule not applied |
| abi 4 | a zero-width bit-field in a packed struct doesn't align the next member | `tape_cc_packed_bitfield` (c_tape_types.c:6922) |
| abi 5 | a record holding a packed inner record with misaligned members goes in registers | c_tape_types.c:5805-5822, 7029 |
| abi 12 | a 16-byte record whose first eightbyte is only unnamed bit-field padding goes in memory | classification of padding |
| abi 7 | an object with an initialized flexible array member gets `sizeof(struct)` as its symbol size | symbol size |
| abi 8 | a call of an `always_inline` C99 inline definition stays an undefined reference (the full pipeline's one-step link too) | no inlining, no definition |
| driver 1 | `-fexceptions`: `__attribute__((cleanup))` gets no landing pad (both paths) | no LSDA |

## 3. Hangs

- driver 3, robust R14: a FIFO as the input or as an include candidate blocks a plain `-c` forever; `--no-tape` and
  clang compile it.
- robust R8: defining a macro that earlier `#define A B` aliases name walks every macro: quadratic.

## 4. The path keeps what the full pipeline refuses (errors accepted)

A kept unit here has a hard error from both clang and `--no-tape`.

- Syntax the declaration parser lets through: a parameter list without a comma (decl A1); `...` not last (A2);
  `[static]` forms (A3); member declarators with no name (A4, robust R4); implicit-int members (A5, R6); a function
  definition after a comma (A7); two tag specifiers run together, `struct S {...} struct T {...} x;` (me 1, decl A8:
  `tape_cc_spec_type`, c_tape_types.c:2857, never sets REPEAT for a second tag); `struct _Alignas(8) S` (A9); a
  declaration as a substatement, `if (x) int y = 7;` (A10); initializer lists with missing or doubled commas (A11,
  robust R3); attribute lists without commas (A12); asm labels on parameters and members (A13); `_Generic(1, :0)` (R5);
  `_Static_assert(1,);` (R12); `_Atomic( )void *p;` (R21).
- Scope and redeclaration: block typedef redefined with another type (B1); block names declared again as another kind
  (B2); block `struct S;` not hiding the outer tag (B3); conflicting asm labels (B4).
- Constant expressions and types: pointer-typed constants where an integer constant expression is required (C1); an
  assignment in a constant expression or constant initializer (C2, R13); `char b[4] = L"a"` (C3); storage classes in
  type names (C4); `va_arg` of an incomplete type (C5); `void _Complex` (C6).
- Dialect: `u8""` before C11 (D1); C23 keywords as identifiers under `-std=c23` (D3); 20 of clang's keywords as
  identifiers (D4).
- Lvalues: `++a = 5`, `(a = b) = 7`, `({ y; }) = 9`, `&++x` in a static initializer (the increment never happens),
  `va_arg(ap, int) = 1` (expr 1-5).
- Types in expressions: `1 || s` with a struct or void operand (expr 6); values of incomplete types (7); casts between
  record types (8, c_tape_expr.c:4894); function pointer to `noreturn` pointer (9); a builtin redeclared with another
  type or defined (10); `__builtin_exit`, `__builtin__exit`, `__builtin__Exit` and 37 `__builtin_NAME` of library functions (`__builtin_isalpha`, `__builtin_strtol`, ...) that clang does not have, compiled as calls of NAME
  (11, 12).
- The front: a poisoned name through `_Pragma` or `##` (pp 5, 6); `#if defined(A E)` with E empty (R22); a universal
  character name clang refuses in a skipped group, kept or not by its 64-byte block (R1); `#if` with 1,024 or more
  `!` (R7); `#elifdef` in a nested skipped group before C23 (pp 13).
- Other: the body of an unreferenced `static` `nodebug` function is never checked (R2); a volatile vector's element
  (abi 6); `bitfield /= int128`, where the full pipeline has an internal compiler error (codegen 6); `-shared` without
  `-fPIC` links (driver 5).

## 5. The path keeps what the full pipeline warns about (default warnings lost)

With `-Werror` each of these is a unit the path writes and the full pipeline refuses.

- One cause, many units: after `#include <string.h>` (stdio.h, stdlib.h, math.h, ...) the unit's first `&&`, `||` and
  `(` tokens are taken as a macro's, so `-Wconstant-logical-operand` and `-Wparentheses-equality` are lost (expr 43: a
  stale token data slot, read at c_tape_expr.c:5654, written at c_tape_front.c:5066).
- `-Wformat`: `%hhd` with a `short` (expr 16, c_tape_expr.c:1293); `%lc`/`%c` with `_Bool` (17); `long` bit-fields
  (18); a format behind a cast (19) or a conditional (20); `format` on a function pointer (21); `%n` with a pointer to
  const (me 7, `tape_cc_format_takes`).
- `-Wimplicit-const-int-float-conversion` at the usual arithmetic conversions: `d < 9223372036854775807`,
  `x + 16777217` (me 4, expr 22): `tape_cc_conversion_check` has no call at binary operators.
- Conversions in dead arms and logical operands (expr 23-25); unused results in conditional arms, logical operands and
  unreachable code (26-30); `x <<= 8` on a `char` (33); self-comparison of members (34); `returns_nonnull` compared
  (35); `-Wreturn-stack-address` through casts and for VLAs (36); `-Wsizeof-array-div`, `-Wsizeof-pointer-memaccess`,
  `-Wstring-plus-char`, `-Wstring-compare`, `-Wabsolute-value`, `-Wstring-plus-int` forms (37-42, 45, driver 18);
  `-Wvoid-ptr-dereference`, `-Wpointer-type-mismatch`, `-Wgnu-folding-constant`, `-Wempty-body`,
  `-Wcompare-distinct-pointer-types` (13-15, 32, 44); a shift of constants converted to `_Bool` (driver 13).
- Declarations: repeated qualifiers after `*` (decl E1); `_Thread_local` on a tag-only declaration (E2); unknown
  register names (E3); attribute argument errors and misplaced attributes (E4-E11).
- The front: non-UTF-8 bytes in narrow literals (pp 1); `#x` against `# x` in a macro redefinition (2); the language's
  own macros redefined (3); `#pragma GCC system_header` in the main file, which then silences the unit (4).
- `-Wall` variant (`c_tape_wall.c`): `-Wuninitialized` decided by text order (driver 12, c_tape_wall.c:18-22);
  `-Wint-in-bool-context`, `-Wchar-subscripts` for a bit-field, `-Wself-assign` in parentheses,
  `-Wtautological-bitwise-compare` (14-17).

## 6. Inconsistencies between the two paths' outputs

- `fabs`, `fabsf`, `fabsl` through `<math.h>` are library calls in a tape object and inline in clang's and the full
  pipeline's: the tape object needs `-lm` (me 2).
- Under `-w` the path still leaves for warnings nothing can print (me 3): coverage, not correctness.
- The FDEs describe the prologue only; at `ret` the CFA rule is stale (driver 2).
- An existing output file is rewritten in place (same inode), so its other hard links change (driver 4).
- `-S` prints `$`-names bare and the text does not assemble (driver 6); `-c -v` is silent when kept (7); GNU readelf
  warns on tape `-g` objects (8); no `STT_FILE` symbol (9).
- `-fPIC` thread-locals use initial-exec (abi 9); const pointers with address initializers are in `.data`, not
  `.data.rel.ro` (10); `visibility("hidden")` on a static gives LOCAL HIDDEN (11); `int a; weak extern int a;` emits
  WEAK (13, c_tape_cc.c:4433-4438).

## 7. Found on the way: the full pipeline (not the tape path)

- `_Generic` of a const array picks `char *` where clang and the tape path pick `const char *` (me 5).
- `tier0.c:6446`: index 16 into `tier0_integer_depths[15]` in a conversion to F80 (me 6; UBSan).
- SIGFPE on `-std=c89` and `void f(inline x);` (robust R19, `check_typo_search`); SIGSEGV on `_Generic` arms with
  shifts in a rejected unit (R20, `check_common_shift_unreached`).
- Internal compiler errors: `bitfield /= int128` (codegen 6); two locals over 2 GiB together (R23).
- False errors or warnings where clang and the tape path are right (expr 46-50, decl C7): `int s[1 ? 2 : n] = { 1 };`,
  an enum with a `long` underlying type passed to `%ld`, `_Generic(x, struct { int a; }: 1, ...)`, warnings after a
  noreturn call, `_Bool x; x += p;`.
- About 20 shapes both paths accept or keep quiet where clang refuses or warns (decl.md section F, pp.md, driver.md
  notes).

## Covered with no difference found

- csmith 2.3.0: 1,468 kept programs (five option sets), 0 run-time differences, 1 compiler crash (section 1).
- Generated programs compared line by line with clang's (`codegen.md` has the table): operators, casts and
  conversions over every integer and floating type (about 580 files, 660,000 compared lines), control flow, register
  pressure, bodies up to 2.6 MiB, pointer arithmetic, `__int128`, `__float128`, `_Complex`, GNU vectors, VLAs,
  cleanup variables, `FENV_ACCESS` under four rounding modes.
- The sanitizer build over all 24,015 probe files: only the crashes above and the tier0 index.
- Every `tests/**/*.c` (5,860 files): no kept unit the full pipeline refuses, but 16-byte atomics (its own limit).
- Mutation fuzzing of 7,861 seeds from `tests/` and the batteries (40,000 mutants without flags, more with random
  flag sets and under the sanitizer build): every tape-only signal reduced to the four crashes of section 1, every
  wrong accept to an entry here. About 195 limit generators (N from 10 to 100,000), 29 run-time table-limit
  generators around every power of two to 4,097, 1,550 size and value probes, odd inputs (empty, NUL, BOM, UTF-16,
  CRLF, an ELF file, random bytes, a directory, `/dev/stdin`): no other tape-only crash, hang or difference.
- Several files a command with mutated preambles (206 seeds, also under `-Wall`, `-fPIC`, `--tape-pipe`): the lane
  findings of section 2 and nothing else; `llvm-dwarfdump --verify` on 500 kept `-g` units is clean.
- Inline assembly (7 kept shapes), `setjmp` with home registers, `_Generic` typing (about 60 cases).

## Issues

Filed on 9 December 2026 in buster14a/buster, grouped by root cause, after every reproduction was run again with a
Release build of main `67317246` (42 merges after the hunt's `5edd8062`). Two entries had changed there: decl E11
(an attribute between a definition's declarator and its body) is fixed and was not filed, and expr 20 (a conditional
format) now leaves for a variable condition and is still kept for a constant one. decl D2 is #4591's consequence and
is recorded in the string-literal issue. `harness/filing/` has the grouping (`groups.py`), the body generator and the
recheck script (`sig.sh`).

| Issue | Title | Findings |
| --- | --- | --- |
| [#4676](https://github.com/buster14a/buster/issues/4676) | Tape path: SIGSEGV on valid code when a signed int/long memory operand behind a register is converted to float/double | codegen 1, robust R15 |
| [#4677](https://github.com/buster14a/buster/issues/4677) | Tape front: SIGSEGV on valid code when a wide/UTF literal's prefix (L, u, U, u8) is the last token of a front segment | robust R16 |
| [#4678](https://github.com/buster14a/buster/issues/4678) | Tape path: SIGSEGV on invalid input (`-1 += 1`; `__builtin_constant_p(1.0/)` under FENV_ACCESS): a value that is no place reaches tape_x_rm | robust R17, robust R18 |
| [#4679](https://github.com/buster14a/buster/issues/4679) | Tape path miscompile: a value cast to (unsigned) __int128 and spilled before its use reads 8 bytes of garbage as its high half | codegen 2 |
| [#4681](https://github.com/buster14a/buster/issues/4681) | Tape path miscompile: a signed bit-field in an 8-byte storage unit, converted to unsigned int and widened, keeps its sign's copies in bits 32-63 | codegen 3 |
| [#4682](https://github.com/buster14a/buster/issues/4682) | Tape path miscompile: a floating, long double or 128-bit value stored to a bit-field is converted to int first | codegen 5 |
| [#4683](https://github.com/buster14a/buster/issues/4683) | Tape path miscompile: __typeof__ of an rvalue keeps the operand's qualifiers, so _Generic picks another association | codegen 4 |
| [#4684](https://github.com/buster14a/buster/issues/4684) | Tape path miscompile: a frame of 2 GiB or more is kept; its size and rbp displacements wrap in 32 bits | robust R23 |
| [#4685](https://github.com/buster14a/buster/issues/4685) | Tape path miscompile: a member declaration that is only a typedef's name (`T;`) becomes an anonymous member | decl A6 |
| [#4686](https://github.com/buster14a/buster/issues/4686) | Tape lanes miscompile: in `-c a.c b.c` a cached header is replayed for a later unit whose macro state differs | pp 9, driver 10, pp 10, pp 11 |
| [#4687](https://github.com/buster14a/buster/issues/4687) | Tape lanes miscompile: text the front makes (__LINE__, __COUNTER__, a paste, a stringification) is followed by an earlier unit's stale bytes | driver 11 |
| [#4688](https://github.com/buster14a/buster/issues/4688) | Tape front: front_skip_scan misses directives and checks in skipped groups (`#/* */else`, a NUL beside `#`, a UCN far from `#`, `#elifdef` before C23) | robust R10, robust R11, robust R1, pp 13 |
| [#4689](https://github.com/buster14a/buster/issues/4689) | Tape front miscompile: a carriage return with no line feed is white space on the path; clang, gcc and the full pipeline end the line there | pp 12, robust R9 |
| [#4690](https://github.com/buster14a/buster/issues/4690) | Tape front: -D/-U values are pasted into the predefines text (a trailing backslash joins the next definition, a newline injects directives) | pp 8 |
| [#4691](https://github.com/buster14a/buster/issues/4691) | Tape front: preprocessor diagnostics the path doesn't give (`#pragma GCC system_header` in the main file, builtin macros redefined, `defined(A E)`, ...) | pp 4, pp 2, pp 3, robust R22, robust R7, pp 7, pp 14 |
| [#4692](https://github.com/buster14a/buster/issues/4692) | Tape front: a name poisoned through _Pragma("GCC poison ...") or made by ## is not refused | pp 5, pp 6 |
| [#4693](https://github.com/buster14a/buster/issues/4693) | Tape path: a narrow string or character literal with bytes that are not UTF-8 is kept (the full pipeline refuses, clang warns) | pp 1 |
| [#4694](https://github.com/buster14a/buster/issues/4694) | Tape path ABI: an empty struct is classified MEMORY (a hidden result pointer; a small record with an empty member passed in memory) | abi 1, abi 2 |
| [#4695](https://github.com/buster14a/buster/issues/4695) | Tape path ABI: a struct with a flexible array member is passed in registers; clang and the full pipeline pass it in memory | abi 3 |
| [#4696](https://github.com/buster14a/buster/issues/4696) | Tape path layout: a zero-width bit-field in a packed struct doesn't align the next member | abi 4 |
| [#4697](https://github.com/buster14a/buster/issues/4697) | Tape path ABI: a record holding a packed inner record whose members land off their alignment goes in registers (clang, gcc, full pipeline: memory) | abi 5 |
| [#4698](https://github.com/buster14a/buster/issues/4698) | Tape path ABI: a 16-byte record whose first eightbyte is only unnamed bit-field padding is passed in memory | abi 12 |
| [#4699](https://github.com/buster14a/buster/issues/4699) | Tape path object: an object whose flexible array member is initialized gets sizeof(struct) as its symbol size | abi 7 |
| [#4700](https://github.com/buster14a/buster/issues/4700) | Tape path: a call of an always_inline C99 inline definition stays an undefined reference (the link fails) | abi 8 |
| [#4701](https://github.com/buster14a/buster/issues/4701) | -fexceptions: __attribute__((cleanup)) gets no landing pad, so the cleanup is skipped when the frame is unwound (both paths) | driver 1 |
| [#4702](https://github.com/buster14a/buster/issues/4702) | Tape path: thread-locals use the initial-exec model under -fPIC | abi 9 |
| [#4703](https://github.com/buster14a/buster/issues/4703) | Tape path: `int a; weak extern int a;` emits a WEAK symbol; a link clang refuses succeeds | abi 13 |
| [#4704](https://github.com/buster14a/buster/issues/4704) | Tape front hang: a FIFO as the input file or as an include candidate blocks a plain -c forever | driver 3, robust R14 |
| [#4705](https://github.com/buster14a/buster/issues/4705) | Tape front: front_unalias walks every macro for each #define of an aliased name (quadratic: 16 s against 0.07 s) | robust R8 |
| [#4706](https://github.com/buster14a/buster/issues/4706) | Tape path wrong accept: a second tag specifier after a tag or typedef name (`struct S {...} struct T {...} x;`) | me 1, decl A8 |
| [#4707](https://github.com/buster14a/buster/issues/4707) | Tape path wrong accept: parameter lists without a comma, `...` that is not last, bad `[static]` forms | decl A1, decl A2, decl A3 |
| [#4708](https://github.com/buster14a/buster/issues/4708) | Tape path wrong accept: member declarators with no name (`int a, ;`, `int a,,b;`, `int *;`) and members with no type specifier (`const a;`) | decl A4, robust R4, decl A5, robust R6 |
| [#4709](https://github.com/buster14a/buster/issues/4709) | Tape path wrong accept: empty or unseparated list elements (`{ 1 2 }`, `{,}`, attribute lists without commas, `_Generic(1, :0)`, `_Static_assert(1,);`) | decl A11, robust R3, decl A12, robust R5, robust R12 |
| [#4710](https://github.com/buster14a/buster/issues/4710) | Tape path wrong accept: a function definition after a comma (`int x, f(void) { ... }`) and a declaration as a substatement (`if (x) int y = 7;`) | decl A7, decl A10 |
| [#4711](https://github.com/buster14a/buster/issues/4711) | Tape path wrong accept: specifier sequences clang refuses (`struct _Alignas(8) S`, `_Atomic( )void *p`, a storage class in a type name, `void _Complex`) | decl A9, robust R21, decl C4, decl C6, decl E1, decl E2 |
| [#4712](https://github.com/buster14a/buster/issues/4712) | Tape path wrong accept: asm labels on parameters and members, two on one declarator, conflicting ones on redeclarations, unknown register names | decl A13, decl B4, decl E3 |
| [#4713](https://github.com/buster14a/buster/issues/4713) | Tape path wrong accept: block-scope redeclarations (a typedef with another type, a name as another kind, `struct S;` not hiding the outer tag) | decl B1, decl B2, decl B3 |
| [#4714](https://github.com/buster14a/buster/issues/4714) | Tape path wrong accept: pointer-typed constants where an integer constant expression is required, and assignments inside constant expressions | decl C1, decl C2, robust R13 |
| [#4715](https://github.com/buster14a/buster/issues/4715) | Tape path wrong accept: a wide string literal initializing a char array, and `u8"..."` read as a string before C11 | decl C3, decl D1, decl D2 |
| [#4716](https://github.com/buster14a/buster/issues/4716) | Tape path wrong accept: C23 keywords (true, false, nullptr, constexpr, thread_local, typeof_unqual) and 20 of clang's extension keywords are taken as identifiers | decl D3, decl D4 |
| [#4717](https://github.com/buster14a/buster/issues/4717) | Tape path: attribute diagnostics the path doesn't give (arguments on attributes that take none, mode, alias, format indices, misplaced attributes) | decl E4, decl E5, decl E6, decl E7, decl E8, decl E9, decl E10 |
| [#4718](https://github.com/buster14a/buster/issues/4718) | Tape path wrong accept: the body of a static nodebug function nothing refers to is never checked | robust R2 |
| [#4719](https://github.com/buster14a/buster/issues/4719) | Tape path wrong accept: results that are not lvalues are assigned and addressed (`++a = 5`, `(a = b) = 7`, `({ y; }) = 9`, `va_arg(ap, int) = 1`) | expr 1, expr 2, expr 3, expr 4, expr 5 |
| [#4720](https://github.com/buster14a/buster/issues/4720) | Tape path wrong accept: operand type checks missing (`1 \|\| s` with a struct, values of incomplete types, casts between record types, function pointer to noreturn pointer) | expr 6, expr 7, expr 8, expr 9, decl C5 |
| [#4721](https://github.com/buster14a/buster/issues/4721) | Tape path wrong accept: builtins redeclared or defined, and 40 `__builtin_NAME` clang doesn't have (`__builtin_exit`, `__builtin_isalpha`) compiled as calls of NAME | expr 10, expr 11, expr 12 |
| [#4722](https://github.com/buster14a/buster/issues/4722) | Tape path: element access through a volatile vector is kept; the full pipeline refuses it ("unsupported") | abi 6 |
| [#4723](https://github.com/buster14a/buster/issues/4723) | Tape path: `compiler x.c -shared -o lib.so` without -fPIC links (the full pipeline and clang + ld fail) | driver 5 |
| [#4724](https://github.com/buster14a/buster/issues/4724) | Tape path: after `#include <string.h>` (and other system headers) the unit's first `&&`, `\|\|` and `(` are taken as a macro's: two default warnings lost | expr 43 |
| [#4725](https://github.com/buster14a/buster/issues/4725) | Tape path: -Wformat gaps (`%hhd` with a short, `%lc` with _Bool, long bit-fields, a format behind a cast or a constant conditional, `%n` with a pointer to const) | expr 16, expr 17, expr 18, expr 19, expr 20, expr 21, me 7 |
| [#4726](https://github.com/buster14a/buster/issues/4726) | Tape path: -Wimplicit-const-int-float-conversion is not checked at the usual arithmetic conversions (`d < 9223372036854775807`, `x + 16777217`) | me 4, expr 22 |
| [#4727](https://github.com/buster14a/buster/issues/4727) | Tape path: conversion warnings lost in dead conditional arms and logical operands (-Wliteral-conversion, -Wnon-literal-null-conversion) | expr 23, expr 24, expr 25 |
| [#4728](https://github.com/buster14a/buster/issues/4728) | Tape path: -Wunused-result / -Wunused-value lost in conditional arms, logical operands, unreachable code, `(&g)();`, tagged types and rint | expr 26, expr 27, expr 28, expr 29, expr 30 |
| [#4729](https://github.com/buster14a/buster/issues/4729) | Tape path: -Wsizeof-array-div, -Wsizeof-pointer-memaccess, -Wsizeof-pointer-div, -Wstring-plus-char, -Wstring-plus-int and -Wstring-compare forms the path misses | expr 37, driver 18, expr 38, expr 45, expr 39, expr 42, expr 40 |
| [#4730](https://github.com/buster14a/buster/issues/4730) | Tape path: twelve other default warnings the path misses (-Wvoid-ptr-dereference, -Wempty-body, -Wshift-count-overflow on char/short, self-comparison, -Wreturn-stack-address, ...) | expr 13, expr 14, expr 15, expr 31, expr 32, expr 33, expr 34, expr 35, expr 36, expr 41, expr 44, driver 13 |
| [#4731](https://github.com/buster14a/buster/issues/4731) | Tape path -Wall variant: -Wuninitialized decided by text order, and -Wint-in-bool-context, -Wchar-subscripts, -Wself-assign, -Wtautological-bitwise-compare forms missed | driver 12, driver 14, driver 15, driver 16, driver 17 |
| [#4732](https://github.com/buster14a/buster/issues/4732) | Tape path: fabs/fabsf/fabsl through <math.h> are library calls; clang -O0 and the full pipeline inline them, so the tape object needs -lm | me 2 |
| [#4733](https://github.com/buster14a/buster/issues/4733) | Tape path coverage: under -w (and -Wno-X) the path still leaves for warnings nothing can print | me 3 |
| [#4734](https://github.com/buster14a/buster/issues/4734) | Tape path: FDEs describe the prologue only; at each function's `ret` the CFA rule is still rbp+16 | driver 2 |
| [#4735](https://github.com/buster14a/buster/issues/4735) | Tape path: an existing output file is rewritten in place (same inode), so its other hard links change | driver 4 |
| [#4736](https://github.com/buster14a/buster/issues/4736) | Tape path -S: a symbol whose name begins with `$` is printed bare and the text does not assemble | driver 6 |
| [#4738](https://github.com/buster14a/buster/issues/4738) | Tape path: small object-file and driver differences from the full pipeline (-c -v silent, readelf warnings on -g objects, no STT_FILE, const pointers in .data) | driver 7, driver 8, driver 9, abi 10, abi 11 |
| [#4739](https://github.com/buster14a/buster/issues/4739) | Checker: SIGFPE on `-std=c89` and `void f(inline x);` (check_typo_search divides by zero) | robust R19 |
| [#4740](https://github.com/buster14a/buster/issues/4740) | Checker: SIGSEGV in check_common_shift_unreached on a rejected unit with _Generic arms that shift | robust R20 |
| [#4741](https://github.com/buster14a/buster/issues/4741) | tier0: the conversion to F80 indexes tier0_integer_depths[15] with 16 | me 6 |
| [#4742](https://github.com/buster14a/buster/issues/4742) | Full pipeline: internal compiler error on `bitfield /= int128` and `bitfield %= int128` (the tape path keeps the unit) | codegen 6 |
| [#4743](https://github.com/buster14a/buster/issues/4743) | Full pipeline: shapes where `--no-tape` differs from clang and the tape path agrees with clang (_Generic of a const array, false errors and warnings) | me 5, expr 46, expr 47, expr 48, expr 49, expr 50, decl C7 |
| [#4744](https://github.com/buster14a/buster/issues/4744) | Both paths: accepted or quiet where clang refuses or warns (found by the tape hunt) | decl notes, pp notes, expr notes, driver notes |

## Limits

- No timing or 9700X run; a cloud container only.
- Third-party corpora (GCC's torture tests, llvm-test-suite) were not downloaded; csmith and the repository's own
  tests were the only corpora.
- One hunt removed shared scratch files near its end (`rm -rf th.*`); a verdict line another hunt read in that minute
  may have been disturbed. Every finding recorded here was rerun afterwards.
- Suspected causes are read from the source and the backtraces, not proven by a fix.

## Files

- `findings/*.md`, `findings/AREA/*`: the findings and their reproduction files.
- `harness/th.sh`: the verdict line (`kept`, the three exit codes, `CONTRACT`, `RUNDIFF`, ...); `split.sh`,
  `runall.sh`: batteries of `//// NAME` sections (`wa1.txt`, `wa2.txt`: 511 single-violation units; `rt1.txt`,
  `rt2.txt`: run-time units); `csm-frozen.sh`, `fixcc.py`, `csm-campaign.sh`: csmith; `asan1.sh`, `sweep.sh`: the
  sanitizer sweep; `README.agents.md`: the instructions each area hunt worked from.
- The scripts and the area files name the hunt's compiler as `/home/user/buster/build/tapehunt/compiler-release` (B)
  and its sanitizer build as `compiler-asan`; set `B=PATH` for `th.sh`, and read a `build/tapehunt/AREA/...` path in
  an area file as the probe tree that finding came from.
- The generators and probe trees (about 800 MB) are not kept; each area file names the generator a finding came from
  and the ones worth keeping are beside the reproductions.
