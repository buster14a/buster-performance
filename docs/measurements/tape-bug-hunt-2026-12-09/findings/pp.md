# Findings: area `pp` (the tape path's front: lexer, preprocessor, includes)

## 1. CONTRACT (+ clang warns): a narrow string or character literal with bytes that are not UTF-8 is kept
Repro: findings/pp/invalid-utf8-literal.c (the file holds raw bytes 0xE9, 0xFF 0x80):
```c
int printf(const char *, ...);
int main(void)
{
    const char *s = "a\xE9z";   /* here: the raw byte 0xE9, not the escape */
    printf("%d %d %d\n", (unsigned char)s[1], (int)sizeof("<FF><80>"), '<E9>');
    return 0;
}
```
```
$ BUSTER_TEST_TAPE_BAILS=b ./compiler-release -c invalid-utf8-literal.c -o t.o; echo $?   -> 0, no bail line, .comment "buster tape", stderr empty
$ ./compiler-release -c --no-tape invalid-utf8-literal.c -o n.o
invalid-utf8-literal.c:4:21: error: invalid or unsupported literal            (exit 1)
$ clang -c invalid-utf8-literal.c
invalid-utf8-literal.c:4:23: warning: illegal character encoding in string literal [-Winvalid-source-encoding]
invalid-utf8-literal.c:5:60: warning: illegal character encoding in string literal [-Winvalid-source-encoding]
invalid-utf8-literal.c:5:66: warning: illegal character encoding in character literal [-Winvalid-source-encoding]
```
The tape object runs as clang's (`233 3 -23`), so this is not a miscompile: the path keeps a unit the full pipeline
refuses (an error, with `-w` too) and of which clang warns by default.
Boundary (pp/w/u*.c): kept for a lone 0xE9, a lone lead byte 0xC3, a lone continuation 0x80, an overlong 0xC0 0x80,
a surrogate ED A0 80, a code point past U+10FFFF (F4 90 80 80), in a concatenation, through an object-like macro's
body that is used, and as a `#`-stringified argument `X("<E9>")`; `'<E9>'` too. Correct: valid UTF-8 in a string
(both paths quiet), `L"<E9>"` and an identifier byte (the path leaves, same error), comments and skipped groups
(quiet everywhere), an unused macro body (quiet everywhere).
Docs: nothing in docs/commands/tape.md or docs/tape-path.md on -Winvalid-source-encoding; no issue found
(searched "invalid-source-encoding", "illegal character encoding").
Suspected cause: c_tape_front.c's literal reader: the narrow character takes `value = *body` (line ~1713) and the
narrow string copies its span (`front_string_add(F, escapes ? NULL : q + 1, span)`, line ~1746) with no UTF-8 check;
only the wide/UTF path (`front_wide_character`, line 1495) validates a sequence.

## 2. CONTRACT: a function-like macro redefined with other white space after `#` is kept (-Wmacro-redefined)
Repro: findings/pp/redefine-hash-space.c
```c
#define STR(x) #x
#define STR(x) # x
const char *s = STR(a);
```
```
$ BUSTER_TEST_TAPE_BAILS=b ./compiler-release -c redefine-hash-space.c -o t.o   -> rc 0, no bail, "buster tape", silent
$ ./compiler-release -c --no-tape redefine-hash-space.c -o n.o
redefine-hash-space.c:2:9: warning: 'STR' macro redefined [-Wmacro-redefined]        (clang: the same line)
```
Boundary (pp/d2.txt rd1..rd25): kept wrongly for `#x`/`# x` either way round, `a #x`/`a # x`, `x # x`/`x #x`,
`#x #x`/`#x # x`, `(#x)`/`(# x)`, `#__VA_ARGS__`/`# __VA_ARGS__`, and `#x`/`#/**/x` (a comment is white space).
Correct: every other white-space difference leaves with "a macro redefined" (`x##y`/`x ## y`, `(x)`/`( x )`,
`-x`/`- x`, `x#x`/`x #x`, object-like `#x`/`# x`); identical white space (`# x`/`#  x`, `#\<newline>x`) is quiet
everywhere. So only the separation between a stringifying `#` and its parameter is not compared.
Docs: nothing on it (grep macro-redefined). Cause: `front_define_from` makes `#` and its parameter one body token
(c_tape_front.c:5046-5061: `tok` is the `#`, then `i += 1` skips the parameter), and stores `tok.flags &
BUSTER_FRONT_TOK_SPACE`, the `#`'s own flag; the parameter token's space flag is dropped, so the redefinition's
comparison (5126-5131) cannot see it.

## 3. CONTRACT: `#undef`/`#define` of the language's own macros is kept (-Wbuiltin-macro-redefined)
Repro: findings/pp/builtin-macro-redefined.c
```c
#undef __STDC__
#undef __STDC_VERSION__
#define __STDC_HOSTED__ 1
int x;
```
```
$ ./compiler-release -c builtin-macro-redefined.c -o t.o        -> rc 0, kept, silent
$ ./compiler-release -c --no-tape builtin-macro-redefined.c -o n.o      (clang prints the same three)
builtin-macro-redefined.c:1:8: warning: undefining builtin macro [-Wbuiltin-macro-redefined]
builtin-macro-redefined.c:2:8: warning: undefining builtin macro [-Wbuiltin-macro-redefined]
builtin-macro-redefined.c:3:9: warning: redefining builtin macro [-Wbuiltin-macro-redefined]
```
Boundary (pp/d2.txt un1..un60): kept wrongly: `#undef` of `__STDC__`, `__STDC_VERSION__`, `__STDC_HOSTED__`,
`__STDC_UTF_16__`, `__STDC_EMBED_NOT_FOUND__`, `__FLT_EVAL_METHOD__`; `#define` of `__STDC__ 1`, `__STDC_HOSTED__ 1`,
`__STDC_VERSION__ 201710L`, `__FLT_EVAL_METHOD__ 0` (the predefined value again, so the path's own "a macro
redefined" check is quiet). Correct: `__FILE__`, `__LINE__`, `__DATE__`, `__TIME__`, `__COUNTER__`,
`__INCLUDE_LEVEL__`, `__TIMESTAMP__`, `__BASE_FILE__`, `__FILE_NAME__`, `__has_*`, `_Pragma` leave ("a builtin macro
undefined"/"redefined"); a `#define __STDC__ 2` leaves ("a macro redefined"); `__GNUC__`, `__INT_MAX__`,
`__STDC_IEC_559__` and the like are quiet in clang too.
Suspected cause: `front_define_from` (c_tape_front.c:5011) and `front_undefine` (5848) test
BUSTER_FRONT_MACRO_BUILTIN, which only the dynamic builtins carry; clang's list also has the language-defined names
(`__STDC*` with a value clang fixes, `__FLT_EVAL_METHOD__`).

## 4. CONTRACT: `#pragma GCC system_header` in the main file is taken, and makes the main file a system header
Repro: findings/pp/system-header-main-file.c
```c
#pragma GCC system_header
#define A 1
#define A 2
int x = A;
```
```
$ ./compiler-release -c system-header-main-file.c -o t.o      -> rc 0, kept, silent
$ ./compiler-release -c --no-tape system-header-main-file.c -o n.o       (clang: the same two warnings)
system-header-main-file.c:1:1: warning: #pragma system_header ignored in main file [-Wpragma-system-header-outside-header]
system-header-main-file.c:3:9: warning: 'A' macro redefined [-Wmacro-redefined]
```
Same for `#pragma clang system_header` and `_Pragma("GCC system_header")`. clang ignores the pragma in the main file;
the path sets `file->system = 1` for whatever file is being read (c_tape_front.c:10274, `front_pragma`), the main
file included, so besides the missing warning the rest of the main file is read as a system header's: a
redefinition there (function-like too: `#define A(x) x` / `#define A(y) y + 1`) is kept. The generator's own checks
still leave (a shift past the width, `if (x = 3)`, -Wformat: pp/d3.txt shm1..shm13). tape.md mentions the pragma only for
the reporting variant (line 2333).

## 5. CONTRACT (accepts what clang refuses): a name poisoned by `_Pragma("GCC poison ...")` is not refused
Repro: findings/pp/pragma-operator-poison.c
```c
_Pragma("GCC poison zz")
int zz;
int main(void) { return zz; }
```
```
$ ./compiler-release -c pragma-operator-poison.c -o t.o       -> rc 0, kept, silent (the object defines zz)
$ ./compiler-release -c --no-tape pragma-operator-poison.c -o n.o        (clang: the same two errors)
pragma-operator-poison.c:2:5: error: attempt to use a poisoned identifier
pragma-operator-poison.c:3:25: error: attempt to use a poisoned identifier
```
Also through a macro: `#define P(x) _Pragma(#x)` / `P(GCC poison zz)` / `int zz;`. The directive form
(`#pragma GCC poison zz` then `int zz;`) leaves correctly, and so does `_Pragma("GCC poison zz")` followed by
`#define zz 1` or `#ifdef zz` (a directive's line is lexed after the pragma). tape.md 1653-1663 describes the poison
scan as running on "every segment and directive line it lexes from a file" after the pragma; the tokens after a
`_Pragma` in the same segment are lexed already (the comment at c_tape_front.c:10414 says so for push/pop_macro, which
therefore leave with "a _Pragma that changes a macro's definition"); `front_pragma_poison` has no such bail.

## 6. CONTRACT (accepts what clang refuses): a poisoned name made by `##` is used
Repro: findings/pp/poison-pasted-name.c
```c
#pragma GCC poison zz
#define CAT(a, b) a##b
int CAT(z, z);
int main(void) { return CAT(z, z); }
```
```
$ ./compiler-release -c poison-pasted-name.c -o t.o       -> rc 0, kept, silent
$ ./compiler-release -c --no-tape poison-pasted-name.c -o n.o
poison-pasted-name.c:3:9: error: attempt to use a poisoned identifier
poison-pasted-name.c:4:29: error: attempt to use a poisoned identifier         (clang: the same at 3:5 and 4:25)
```
`front_poison_scan` reads the names a lexer took from a file's text; a paste's result is lexed into the paste's own
sink and never scanned. (A macro defined before the pragma that expands to the name is quiet in clang too; this one
is not.)

## 7. CONTRACT (minor; the full pipeline is the odd one): `#include "/dev/null"`
findings/pp/include-dev-null.c: `#include "/dev/null"` (or `</dev/null>`) and `int x;`. The path keeps it (as clang
compiles it); `--no-tape` says `fatal error: '/dev/null' file not found`, exit 1. Build systems use this include to
probe compilers. (`/dev/zero`, `/dev/full`: both paths refuse alike; `/proc/version`: both read it as clang does.)

## Both paths silent where clang warns by default (brief; shared gaps, not the tape path's alone)
- `#define D defined(X)` / `#if D` (also `defined X`, `#define D defined` / `#if D X`): -Wexpansion-to-defined.
- `#if true` (C17): -Wundef-true ("'true' is not defined, evaluates to 0").
- `#define X ''`: -Winvalid-pp-token ("empty character constant") in an unused macro body.
- `#define __VA_OPT__ 1`, `#undef __VA_OPT__`: -Wvariadic-macros ("__VA_OPT__ can only appear in the expansion of a
  variadic macro").

## 8. MISCOMPILE + CONTRACT: `-D`/`-U` values are pasted into the front's predefines text
Three shapes of one cause (the front lexes the command line's definitions as text lines; the full pipeline had
this as #1494, closed):

**8a. MISCOMPILE: a `-D` value ending in a backslash swallows the next `-D`.** findings/pp/define-trailing-backslash.sh
```
$ compiler-release -c '-DY=a\' -DX=1 t.c       (t.c prints whether X is defined)
tape rc=0 bails=[]      no-tape rc=0      clang rc=0        (all three silent)
t: X defined: 0
n: X defined: 1
c: X defined: 1
```
On the path `Y` is `a#define X 1` and `X` is not a macro (pp/w/cl3.c prints `[a#define X 1] [X]`; clang `[a\] [1]`).
The last `-D` on the line ending in a backslash is harmless. A Windows-style path value (`-DROOT=C:\src\ -DNDEBUG`)
has this shape.

**8b. MISCOMPILE: text after a newline in a `-D` value is compiled.** findings/pp/define-embedded-newline.{c,sh}
```
$ compiler-release -c '-DY=1
#define Z 2' define-embedded-newline.c         -> tape rc=0, kept, silent; program prints "1 2"
--no-tape and clang: "warning: macro 'Y' contains embedded newline; text after the newline is ignored"; "1 Z"
```
Declarations too: `-D'Y=1<newline>int W_injected = 7;'` gives the tape object a `D W_injected` symbol that clang's
and `--no-tape`'s objects don't have. (`-U'Y<newline>#define Z 2'`: the path does as clang does and defines Z;
there `--no-tape` warns and ignores, so the two buster paths disagree that way round.)

**8c. CONTRACT: redefinitions on the command line are quiet.** `compiler-release -c -DX=1 -DX=2 r.c` is kept
silently (value 2, as clang's); `--no-tape` and clang: `<command line>:2:9: warning: 'X' macro redefined
[-Wmacro-redefined]`. Same for a predefined macro given another value (`-Dlinux=2`, `-D__x86_64__=2`,
`-D__INT_MAX__=5`, `-D__OPTIMIZE__=2 -O2`, `-D_FORTIFY_SOURCE=2 -D_FORTIFY_SOURCE=0`), for function-like ones
(`-D'F(a)=a' -D'F(b)=b'`), and for `-D__STDC__=1`, `-U__STDC__`, `-D__STDC_VERSION__=199901L`
(-Wbuiltin-macro-redefined, finding 3 from the command line). Correct: `-D__FILE__=1`, `-U__FILE__`, `-D__LINE__`,
`-D__COUNTER__`, `-D_Pragma`, `-D__has_include` leave; malformed names and parameter lists leave with the full
pipeline's error; `-DX=1 -DX=1`, `-DX -DX=1`, `-DX=1 -UX -DX=2` are quiet everywhere.
Probes: pp/w/cl.c, cl2.c, cl3.c with the option lists in this session's log (the `t ...` lines).
Cause: the command line's lines are read as a system header's (`front_predef_*`, c_tape_front.c ~4240-4350: one
"line" per definition up to its `\n`, lazily lexed where the name is first used), so a redefinition is quiet as in a
system header, a value's newline starts a new line of text, and a final backslash splices the next line. clang
truncates a value at its first newline and writes a body that ends in a backslash with one more backslash-newline.

## 9. MISCOMPILE: in a command of several units, a header's `#x` / `a##b` of a name is replayed from the first unit for a unit where that name is a macro

Highest-priority finding of this area. Repro directory: findings/pp/lane-cache-stringify/ (`h.h`, `a.c`, `b.c`,
`main.c`, `run.sh`; `is-enabled/` has the Linux kernel's `IS_ENABLED` shape; `siblings.py` + `siblings-cases.py`
print the boundary table below; `genmulti.py` is the generator that found it and `minmulti.py` its minimizer).
```
h.h:    #define STR(x) #x
        #define XSTR(x) STR(x)
        static inline const char *cfg(void) { return XSTR(CFG); }
a.c:    #define CFG 0
        #include "h.h"
        const char *a(void) { return cfg(); }
b.c:    #include "h.h"
        const char *b(void) { return cfg(); }
        /* padding so that this unit is the larger one and is compiled first ... */
main.c: prints a() and b()

$ cd findings/pp/lane-cache-stringify && ./run.sh
multi (--lanes 1) rc=0 bails: 0            <- compiler-release -c -w --lanes 1 a.c b.c main.c
multi:   a=CFG b=CFG                       <- WRONG: a.c's object holds "CFG"
singles: a=0 b=CFG                         <- compiler-release -c -w a.c -o a.o; ... b.c; ... main.c
no-tape multi: a=0 b=CFG                   <- compiler-release --no-tape -c -w a.c b.c main.c
clang -O0: a=0 b=CFG
clang -O2: a=0 b=CFG
a.o: DIFFERS from its single compile
default lanes: a.o differs from its single compile in 5 of 10 runs
```
No diagnostic, exit 0, no leave (`BUSTER_TEST_TAPE_BAILS` empty), with or without `-w`. With the default lane
count on this 4-core machine the result changes from run to run (5 of 10 and 8 of 10 runs wrong for the two
repros: it depends on which lane takes which unit, so the same command gives different objects); `--lanes 1` and
`--lanes 2` were wrong every time. `is-enabled/run.sh`: `IS_ENABLED(CFG) ? "yes" : "no"` in a header's inline
function gives `a=no b=no` where singles, `--no-tape` and clang give `a=yes b=no`.

Boundary (siblings.py; `multi` is `-c -w --lanes 1 a.c b.c main.c`):
```
BUG  [XSTR(CFG)]                      multi: a=CFG b=CFG       | singles and clang: a=0 b=CFG
ok   [XSTR(CFG) a first]              (the unit that defines CFG is the larger one, compiled first)
ok   [XSTR(CFG) both define]          a=0 b=1   (CFG is a macro in the recording unit: its value is a dependency)
ok   [XSTR(CFG) b defines]            a=CFG b=1 (b, first, defines it; a, replaying, doesn't: checked)
ok   [STR direct]                     a=CFG b=CFG (no argument pre-expansion: right by the language)
BUG  [paste]  XCAT(CFG, _x)           multi: a=CFG_x b=CFG_x   | a=foo_x b=CFG_x
BUG  [object macro XSTR(CFG)]         multi: a=CFG b=CFG       | a=0 b=CFG
BUG  [function-like CFG in one unit]  XSTR(CFG(1)): multi a=CFG(1) b=CFG(1) | a=1+1 b=CFG(1)
BUG  [unit undefines a -D macro]      -DCFG=7, b.c has `#undef CFG`: multi a=CFG b=CFG | a=7 b=CFG
BUG  [__VA_ARGS__ stringified]        multi: a=1, CFG b=1, CFG | a=1, 0 b=1, CFG
BUG  [sizeof stringified]             sizeof(XSTR(CFG)) == 2: multi a=longer | a=len1
ok   [plain use] / [ID(CFG)] / [ID(ID(CFG))] / [object macro body names CFG]   a=macro b=ident
ok   [ifdef]                          `#ifdef CFG` in the header: a=def b=undef
ok   [same -D for both]               a=7 b=7
```
Also wrong (pp/lc/c2.py, c3.py; object of the multi-unit command differs from the single compile's): the header's
`#if XCAT(OPT_, CFG)` (a pasted name tested in a condition), and `sizeof(XSTR(FOO))` with `-DFOO=31415` or
`sizeof(XSTR(__x86_64__))` where the unit compiled first has `#undef` of that name.

So: wrong exactly when (1) the unit compiled first includes the header while NAME is not a macro, (2) a later unit
on the same lane includes it with NAME defined, and (3) the header's only use of NAME is as a macro argument that
is pre-expanded and then stringified or pasted (or counted), so that NAME never reaches the header's output as an
identifier token. Units are not compiled in command order (the larger file went first here), so which unit is
wrong depends on file sizes and, with several lanes, on scheduling.

Generator: `python3 genmulti.py SEED COUNT --lanes 1` (random projects of headers with guards/`#pragma once`,
per-unit `CFG_*` macros, `XSTR`, pastes, `__COUNTER__`, pack, push_macro; oracle: each object of the multi-unit
command is byte-identical to its single compile). 30 of 3,000 projects (13,293 units) differed, every one of this
class (pp/fail/multi/seed*; pp/fail/multi/min2274 is one minimized by minmulti.py).

Docs: docs/commands/tape.md:195 says the path "keeps no state between compiles or across threads but its tests'
own switches"; since #4599 ("Tape: single-thread throughput and 6-layer persistent lane cache") a lane keeps
headers' preprocessed records between the units it compiles. Open issue #4642 is another lane-cache fault (the
preamble snapshot loses library builtin symbols; a unit stays on the path where it leaves alone); this one is not
reported there.

Suspected cause: Layer 5's header record (`front_hrec_*`, c_tape_front.c ~12240-13300; bounds in
c_tape_cache.c:42-60). A record's validity for a later unit is a list of dependencies (`TapeHeaderDep`:
"0: must be undefined; != 0: defined") added where a macro is read (`front_hrec_read_exact`, 12344) or a name is
tested (`front_hrec_read_exist_id`, called from `defined`/`#ifdef`/`#if` identifiers at 7747, 8023, 8103, 10535),
plus the identifiers the header EMITS (`front_hrec_ident_add` with BUSTER_HIDENT_TOKEN, 13039-13140), which a
replaying unit must not have as macros. An identifier that is not a macro when it is met inside a function-like
macro's argument and then disappears into a string literal or a pasted name is neither: nothing records "CFG must
be undefined", and the replay hands the first unit's `"CFG"` to a unit where CFG is `0`.

## 10. MISCOMPILE: in a command of several units, a header's `#undef NAME` is lost for a later unit when the first unit didn't have NAME defined

Repro directory: findings/pp/lane-cache-undef/ (`h.h`, `a.c`, `b.c`, `main.c`, `run.sh`; `lc.py` + `lc-cases.py`
are the object-identity probes that found it: `python3 lc.py lc-cases.py`).
```
h.h:    #undef FAST
a.c:    #define FAST 1
        #include "h.h"
        const char *a(void) {
        #ifdef FAST
            return "FAST still defined";
        #else
            return "undefined";
        #endif
        }
b.c:    the same without the #define (and larger, so that it is compiled first)

$ cd findings/pp/lane-cache-undef && ./run.sh
multi (--lanes 1) rc=0 bails: 0
multi:   a=FAST still defined b=undefined      <- WRONG
singles: a=undefined b=undefined
no-tape multi: a=undefined b=undefined
clang -O0: a=undefined b=undefined
clang -O2: a=undefined b=undefined
a.o: DIFFERS from its single compile
default lanes: a.o differs from its single compile in 5 of 10 runs
```
Boundary (lc-cases.py, `b:` = b.c compiled first, `a:` = a.c first):
```
undef-noop-recorded      b:OBJDIFF(a.c) | a:ok        the repro
undef-in-nested          b:OBJDIFF(a.c) | a:ok        the #undef is in a header that h.h includes
undef-guarded            b:OBJDIFF(a.c) | a:ok        h.h has an include guard
undef-once               b:OBJDIFF(a.c) | a:ok        h.h has #pragma once
undef-fnlike             b:OBJDIFF(a.c) | a:ok        a.c's macro is function-like
undef-cmdline            b:OBJDIFF(a.c)               -DCFG=3; b.c does `#undef CFG` itself before the include
undef-predef             b:OBJDIFF(a.c)               `#undef unix` in h.h; b.c undefines it before the include
undef-then-ifdef-in-header  ok                        the header itself tests the name after its #undef
header-undef-redefine    ok                           `#undef CFG` + `#define CFG 2` in the header
define-same-then-undefined  ok                        a `#define` that was a benign redefinition in the first unit
```
The usual shapes are a header that ends with `#undef` of its helper names or that turns a switch off (`#undef
NDEBUG`, `#undef min`, `#undef linux`) and a unit that happens to define that name itself.
Suspected cause: `front_undefine` (c_tape_front.c:5848-5860) changes the macro table, and with it calls
`front_hrec_write` (4102, 12306), only when the name is a macro (`else if (m != 0)`); with the name undefined in
the recording unit the header's record gets neither a write (BUSTER_TAPE_HOP_UNDEF, 13089) nor an "is undefined"
dependency, so the replay for a unit that defines the name leaves it defined.

## 11. MISCOMPILE: in a command of several units, `#ifdef unix` / `#ifdef linux` in a header is replayed as "undefined" after a unit that undefined the name

Repro directory: findings/pp/lane-cache-unix/ (`h.h`, `a.c`, `b.c`, `main.c`, `run.sh`).
```
h.h:    #ifdef unix
        #define V "unix is defined"
        #else
        #define V "unix is not defined"
        #endif
        static inline const char *os(void) { return V; }
a.c:    #undef unix
        #include "h.h"
        const char *a(void) { return os(); }      (+ padding: compiled first)
b.c:    #include "h.h"
        const char *b(void) { return os(); }

$ cd findings/pp/lane-cache-unix && ./run.sh
multi (--lanes 1) rc=0 bails: 0
multi:   a=unix is not defined b=unix is not defined     <- WRONG for b
singles: a=unix is not defined b=unix is defined
no-tape multi, clang -O0, clang -O2: a=unix is not defined b=unix is defined
b.o: DIFFERS from its single compile
default lanes: b.o differs from its single compile in 7 of 10 runs
```
Boundary: of 23 predefined names tried in this shape only `linux` and `unix` are wrong (`__unix`, `__linux__`,
`__unix__`, `__gnu_linux__`, `__ELF__`, `__x86_64__`, `__amd64`, `__SSE__`, `__STDC__`, `__GNUC__`, `__CHAR_BIT__`,
`__LP64__`, `_LP64`, `__clang__`, `__OPTIMIZE__`, `__NO_INLINE__`, `__k8`, `__znver5`, `__AVX__`, ... are right), and
a `-DFOO` name that one unit undefines is right. The same order (the unit that undefines first) with the name
stringified (`sizeof(XSTR(__x86_64__))`, `sizeof(XSTR(FOO))` with `-DFOO=31415`) is finding 9 again.
Suspected cause: a dependency's and an emitted identifier's "may be a predefined macro that is not materialised
yet" flag is computed only for names that start with an underscore (c_tape_front.c:12286
`.flags = (uint8_t)(F->predef_active != 0 && len >= 2u && name[0] == '_' && front_predef_may_exist(F, name, len))`,
the same test at 12447, 2094, 2121, 2186, 2959, 5784); `linux` and `unix` are the two predefined macros of this
target (gnu modes) that don't, so "must be undefined" passes for a unit whose lazily defined `unix` hasn't been
looked at yet. A single compile reads them right (`CAT(un, ix)`, `#if CAT(li, nux)`, `XSTR(unix)` all as clang).

## 12. MISCOMPILE: a carriage return that no line feed follows is white space on the path; clang, gcc and `--no-tape` end the line there

Repros: findings/pp/lone-cr-comment.c, lone-cr-line.c, lone-cr-string.c (each has one or two lone `\r` bytes; view
with `od -c`). Generator of the batch that found it: findings/pp/odd-files.py (needs pp/h.py).
```
lone-cr-comment.c:
int printf(const char *, ...);
int main(void)
{
    int v = 1; // the next statement follows a lone carriage return<CR>    v = 2;
    printf("%d\n", v);
    return 0;
}
$ compiler-release -c lone-cr-comment.c -o t.o    -> rc 0, silent, no leave (BUSTER_TEST_TAPE_BAILS empty)
$ compiler-release t.o -o t.exe && ./t.exe          -> 1
--no-tape, clang -O0, clang -O2, gcc                -> 2      (the comment ends at the CR; `v = 2;` is code)
```
Siblings (tape / `--no-tape` / clang):
```
lone-cr-line.c    `int a = __LINE__;<CR><CR>int b = __LINE__;`     2 2  /  2 4  /  2 4
                  `<LF><CR><LF><CR>` between the two                 2 4  /  2 5  /  2 5
// c<CR><CR>v = 2;                                                   1    /  2    /  2
lone-cr-string.c  `sizeof("a<CR>b")`      kept, prints 4  /  error: expected expression  /  error (missing terminating '"')
`#define V 1 // a<CR>b`, `#<CR>define V 1`, `#define<CR>V<CR>1`, `'<CR>'`, `S(a<CR>b)` stringified:
                  kept silently  /  error  /  error      (pp/odd.results: in-lcomment-cr, after-hash-cr, ...)
```
Right: CR LF everywhere, LF CR ending a comment, a CR inside a block comment, backslash-CR in a line comment
(clang splices there too: all three print 1). Leaves, so right: a lone CR ending a `#define` line whose next line's
names then aren't declared, a file with only CRs that starts with `#if`, `#pragma once<CR>`.
findings/pp/lone-cr-whole-file.c (old Mac line ends: every line ends in a lone CR, the first is a `#define`):
`compiler-release -c -w lone-cr-whole-file.c -o t.o` is rc 0, silent, no leave, and `nm t.o` prints NOTHING (the
whole file is that directive's line); `--no-tape` and clang give `T main`, `U printf`, `B q`.
Docs: docs/tape-path.md:1199 ("Carriage returns": the front's blanks are `front_is_blank`'s) and tape.md:633/660
speak of a carriage return before its newline only. No issue found for a lone one.
Cause: `front_is_blank` (c_tape_front.c:1188) counts `\r` as a blank wherever it stands, and the line-comment,
directive-line, string and line-count code look for `\n` alone; clang's lexer takes `\r`, `\n` and `\r\n` each as
one end of line.

## 13. CONTRACT: `#elifdef` / `#elifndef` inside a skipped group's nested conditional is quiet before C23

Repro: findings/pp/elifdef-nested-skipped.c
```
#if 0
#if 0
int a;
#elifdef __STDC__
int b;
#endif
#endif
int v = 1;
$ compiler-release -c elifdef-nested-skipped.c      -> rc 0, silent, kept (no leave)
$ compiler-release --no-tape -c ... ; clang -c ...
elifdef-nested-skipped.c:5:2: warning: use of a '#elifdef' directive is a C23 extension [-Wc23-extensions]
```
Boundary (tape / no-tape / clang warnings): nested in a skipped group, whatever the inner `#if`'s value and
whether the outer group is `#if 0`, `#ifdef X` or the `#else` of `#if 1`: 0 / 1 / 1 (two `#elifdef` lines: 0/2/2;
`#elifdef` without a name or with `3` there: 0/1/1). At the level the front reads (`#if 0` + `#elifdef X`,
`#if 1` + `#elifdef X`, after an `#elif 0`) the path leaves ("#elifdef or #elifndef"). `-std=c23`/`gnu23`: silent
everywhere, right.
Cause: the leave for these two directives is made where a conditional's own line is read; the skipper of a
nested conditional inside a skipped group only counts `#if`/`#endif` depth.

## 14. CONTRACT (minor): an include-search entry that can't be opened for another reason than "no such file" is skipped

Repro: findings/pp/include-search-errno.sh (makes a symlink loop `a/x.h -> x.h` and a 300-byte name; the batch that
found it is findings/pp/include-search-probes.py, needs pp/h.py).
```
loop: tape rc=0 leaves=0                       <- `#include <x.h>` with -Ia -Ib: kept, takes b/x.h
loop.c:1:10: fatal error: cannot open file 'a/x.h': Too many levels of symbolic links      (--no-tape)
loop.c:1:10: fatal error: cannot open file 'a/x.h': Too many levels of symbolic links      (clang)
long: tape rc=0 leaves=0                       <- `#if __has_include("nnn...300 n's.h")`: kept, false
long.c:1:19: fatal error: cannot open file './nnnnnnnnnnnnnnnnnnnnnnnnnn...               (--no-tape and clang)
```
Right in the same batch (50 probes, all as clang at run time): a directory named as the header (leaves), a dangling
symlink in the first directory, `./`, `//`, `a/../`, `..` through a symlink, names with spaces, `#`, `%`, quotes,
a backslash or `//` and `/*` in them, a 250-byte name, quote/angle/-iquote/-isystem/-idirafter order, a directory
given by -I and -isystem both, #include_next, includer-relative chains through symlinks, `#pragma once` by three
spellings and for two copies, a directory of 6,000 headers, 300 -I directories (leaves: "the front's setup").
Same family as finding 7 (`/dev/null`), the other way round: there the path includes what `--no-tape` can't.

## Notes outside the tape path's classes (the path leaves; recorded once, not hunted)

- The full pipeline rejects a no-break space, U+2028 or U+200B between tokens ("notape-rejects-clang-ok" lines of
  pp/odd.results: in-ws-nbsp, in-code-u2028, ...) where clang takes them as white space with a warning; the tape
  path leaves ("a character the front doesn't take"), so both buster paths print the same error.
- `pp/odd.results` in-stringified-nbsp / in-stringified-u2028: the path leaves and the full pipeline's program
  prints another `sizeof(S(a<NBSP>b))` than clang's (NOTAPE-RUNDIFF).
- `-std=c89` / `-ansi`: a `//` comment is an error on both buster paths ("a // where C89 has no line comments");
  clang compiles it (and reads `4 //* c */ 2` as 4 / 2).
- clang itself aborts on a line of 65,533 or more backslash-newline splices (pp/big.results splices-*); both
  buster paths compile it.
