# Tape path bug hunt, 9 December 2026

A differential hunt for new bugs, wrong accepts and inconsistencies on the compiler's tape path
(`src/buster/compiler/c_tape*.c`) at buster `5edd8062` (main of 9 December 2026). Nothing here is fixed and no issue
is filed; this record is the list, the reproductions and the tools.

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
