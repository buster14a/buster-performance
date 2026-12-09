# Findings: area `driver` (variants, options, outputs)

Compiler: build/tapehunt/compiler-release. clang 23.1.8. All commands run from build/tapehunt unless stated.

## 1. MISCOMPILE: `-fexceptions` is accepted, `__EXCEPTIONS` is predefined, but `__attribute__((cleanup))` gets no landing pad: the cleanup does not run when the frame is unwound (pthread_exit / pthread_cancel / a C++ throw through the C frame)

Repro (pure C, kept by the tape path): findings/driver/fexceptions-cleanup-pthread-exit.c

```c
int printf(const char *, ...);
typedef unsigned long pthread_t;
int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
int pthread_join(pthread_t, void **);
void pthread_exit(void *);
static void cl(int *p){ printf("cleanup %d\n", *p); }
static void *th(void *a){ int x __attribute__((cleanup(cl))) = 8; pthread_exit(0); return 0; }
int main(void){ pthread_t t; pthread_create(&t, 0, th, 0); pthread_join(t, 0); printf("done\n"); return 0; }
```

```
$ ./compiler-release -c -fexceptions px.c -o px.o && readelf -p .comment px.o | grep tape   # "buster tape": kept
$ clang px.o -o px && ./px
done
$ ./compiler-release -c --no-tape -fexceptions px.c -o pxn.o && clang pxn.o -o pxn && ./pxn
done
$ clang -fexceptions px.c -o pxc && ./pxc          # -O0 and -O2 agree
cleanup 8
done
```

`./th.sh driver/eh/px.c -fexceptions` -> `kept=yes t=0 n=0 c=0 ok RUNDIFF NOTAPE-RUNDIFF`; without `-fexceptions` all three agree
(`done` only), so the option is what the behaviour depends on.

Siblings:
- findings/driver/fexceptions-cleanup-cframe.c + fexceptions-cleanup-thrower.cpp: a C++ `throw` through the tape-compiled C frame
  (`clang++ t.cpp c_t.o`): clang's C object prints `cleanup 7` then `caught`; the tape object and `--no-tape`'s print `caught` only.
  `readelf -SW`: clang's object has `.gcc_except_table`, the tape object has none (no LSDA, no personality in `.eh_frame`).
- findings/driver/fexceptions-pthread-cleanup-push.c: because `-fexceptions` predefines `__EXCEPTIONS` (c_predefines.c:4268), glibc's
  `<pthread.h>` switches `pthread_cleanup_push` to its `__attribute__((__cleanup__))` implementation; with
  `-fexceptions` a cancelled thread's pushed handler is then never called (clang prints `handler pushed`, `cleanup 7`, `cleanup 8`;
  buster prints none of them). That unit leaves the tape path (`an attribute the path doesn't know`), so this sibling shows the
  full pipeline alone; without `-fexceptions` (no `__EXCEPTIONS`) glibc uses its setjmp-based handlers and all three agree.

Boundary: needs `-fexceptions` and an object with `cleanup` that is live across a call that unwinds. `-fno-exceptions` after it
restores agreement with clang (clang then runs no cleanup either).
Docs: docs/commands/checker.md:1471 says "C `-fexceptions` is handled separately: it requests implemented unwind tables, not
merely a no-op"; docs/unwind.md:313-320 describe the FDEs only. Nothing documents that cleanups are skipped on unwinding. No issue
found (`fexceptions cleanup`, `cleanup landing pad exceptions unwind`).
Suspected cause: neither path emits an LSDA/personality (`__gcc_personality_v0`) for scopes with cleanups; the option only switches
unwind tables on (c_checker_driver.c `unwind_tables`) and defines `__EXCEPTIONS`. Either refuse `cleanup` under `-fexceptions`
(leave/"unsupported"), or don't predefine `__EXCEPTIONS`, or emit the landing pads.

## 2. INCONSISTENCY: the tape path's FDEs describe the prologue only: at each function's `ret` (after `leave`) the CFA rule is still `rbp+16`, so an unwind from that instruction skips the caller's frame (gdb `bt`, any asynchronous unwinder)

Repro: findings/driver/fde-no-epilogue-ret.c

```c
int printf(const char *, ...);
int leaf(int x){ return x + 1; }
int mid(int x){ return leaf(x) * 2; }
int main(void){ printf("%d\n", mid(3)); return 0; }
```

```
$ ./compiler-release -c -g bt.c -o bt.o && clang bt.o -o bt.exe          # "buster tape"
$ objdump -d bt.o | grep -A8 '<leaf>:'      # ... 14: leave   15: ret
$ gdb -batch -ex 'break *(leaf+0x15)' -ex run -ex 'x/i $pc' -ex bt bt.exe
=> 0x555555555155 <leaf+21>:	ret
#0  0x0000555555555155 in leaf (x=3) at bt.c:2
#1  0x0000555555555195 in main () at bt.c:4            <- `mid` is missing
$ llvm-dwarfdump --eh-frame bt.o      # every FDE: advance 1, def_cfa_offset 16, offset rbp, advance 3, def_cfa_register rbp, nops; nothing after
```

Expected (clang -g -O0, stopped at leaf's `pop %rbp` / `ret`): `#0 leaf  #1 mid  #2 main`. The full pipeline's FDEs have the epilogue
row (`llvm-dwarfdump --eh-frame` of the `--no-tape` object: `DW_CFA_advance_loc ... DW_CFA_def_cfa_offset: +8` before `ret`).
Same without `-g` (`.eh_frame` is what `backtrace()`, perf's DWARF call graphs and asynchronous cancellation read): the option
advertised is `-fasynchronous-unwind-tables` (the default), whose contract is a correct row at every instruction.
Boundary: every tape function (all end in `leave; ret`; the FDE templates in c_tape_elf.c:540-545 end at `DW_CFA_def_cfa_register`);
unwinding from call sites (C++ throw through 18 frame shapes x 17 option sets, `_Unwind_Backtrace`) is correct: only the 1-byte `ret`
window (and each extra return's) is wrong. Not documented (docs/tape-path.md:173 "one FDE a function"); no issue found
(`tape FDE epilogue ret CFA`).
Suspected cause: c_tape_elf.c `tape_fde_*` templates have no `DW_CFA_remember_state`/`def_cfa rsp+8`/`restore_state` around returns.

## 3. HANG: a FIFO as the input (or as any include candidate) hangs a plain `-c` forever; `--no-tape` (and for the input, clang) compile it

Repro: findings/driver/fifo-input-hang.sh (creates a temp dir; every step under `timeout`).

```
$ mkfifo f.c; (echo 'int x = 1;' > f.c &); timeout 10 ./compiler-release -c f.c -o f.o; echo $?
124                                   # hung; no output
$ (echo 'int x = 1;' > f.c &); timeout 10 ./compiler-release -c --no-tape f.c -o fn.o; echo $?; nm fn.o
0
0000000000000000 D x
$ (echo 'int x = 1;' > f.c &); timeout 10 clang -c f.c -o fc.o; echo $?
0
$ mkfifo inc.h; printf '#if __has_include("inc.h")\nint y;\n#endif\nint x;\n' > has.c
$ timeout 5 ./compiler-release -c has.c -o h.o; echo $?            # 124 (hang)
$ timeout 5 ./compiler-release -c --no-tape has.c -o h.o; echo $?  # 0
$ printf '#include "inc.h"\nint x;\n' > use.c
$ timeout 5 ./compiler-release -c use.c -o u.o; echo $?            # 124 (hang)
$ timeout 5 ./compiler-release -c --no-tape use.c -o u.o; echo $?  # 1, "use.c:1:10: fatal error: 'inc.h' file not found"
```

strace of the first: the driver reads the FIFO once to EOF (`openat("ff.c", O_RDONLY|O_NOCTTY|O_CLOEXEC)`, `read` = 11, `read` = 0),
then the tape front opens the path again, `openat(AT_FDCWD, "ff.c", O_RDONLY|O_CLOEXEC)`, which blocks for a writer that never comes.
Documented contract it breaks: docs/cc-driver.md:112-117 ("A primary input that is a character device, FIFO, socket, or `/dev/fd/N`
pipe is read ... once, with `read()` until EOF ... Include search does not change: a speculative probe of a FIFO stays non-blocking
and still is not a regular file") and docs/commands/driver.md:589.
Boundary: a `/dev/fd/N` pipe (`-x c <(echo ...)`), `/dev/stdin` and `-x c -` are fine (the reopen succeeds or the text is handed
over, and the front then leaves for `the front's setup or the input`); only a path whose `open()` blocks hangs: a named FIFO as
the main file, as `-include`, as a `#include`/`__has_include` candidate anywhere on the search path (`-Idir` with `dir/stdio.h` a FIFO
hangs `#include <stdio.h>` too). Also with `-g`, `-Wall`, `-S` and a link (all go through the same front).
Suspected cause: c_tape_front.c:18916 (`open(request->input_path, O_RDONLY | O_CLOEXEC)` before the `S_ISREG` check on the next
lines), c_tape.c:226, and the include opens at c_tape_front.c:11765/11803/11835 (`open`/`openat` without `O_NONBLOCK`; the regular-file
test comes after, at 11944). The driver passes its cached text only for `-` (`check_driver_tape_stdin`). No issue found (`FIFO tape input hang`).

## 4. INCONSISTENCY: the tape path rewrites an existing output file in place (same inode), so other hard links of the old object change too, and a source hard-linked to the output is destroyed; `--no-tape` and clang replace the file

Repro: findings/driver/hardlink-output-inplace.sh

```
$ echo 'int v1(void){ return 1; }' > v1.c; echo 'int v2(void){ return 2; }' > v2.c
$ ./compiler-release -c v1.c -o x.o; ln x.o saved.o; ./compiler-release -c v2.c -o x.o; nm saved.o; stat -c %h x.o
0000000000000000 T v2        # the saved copy now holds the NEW object; 2 links
$ (same with --no-tape)       -> saved.o: T v1; x.o has 1 link
$ (same with clang)           -> saved.o: T v1; x.o has 1 link
$ cp v1.c src.c; ln -f src.c out.o; ./compiler-release -c src.c -o out.o; file -b src.c
ELF 64-bit LSB relocatable, x86-64 ...     # rc=0, the source file is gone
$ (same with --no-tape or clang)  -> rc=0, src.c: ASCII text
```

Same for the `-g` and `-Wall` variants (`-c -g`, `-c -Wall`: saved.o holds v2). `-S` (the path's text through the driver's
writer) does replace the file. What it matters for: `cp -al build build.bak` snapshots, hard-linked object caches/stores
(ccache `hard_link`, content stores) are silently mutated by the next compile; and an interrupted or failed write (ENOSPC) leaves
the previous good object half overwritten where the other two leave it intact.
Docs: docs/tape-path.md:173-174 says the object is "written with `writev` over the file without truncating it first" (a speed
choice); docs/cc-driver.md:49-52 says "Existing input/output aliases, including hard links ... are rejected before compilation",
which this command is not (rc=0 by both paths; only the tape path then destroys the source). Not found as an issue.
Suspected cause: `tape_object_write` (c_tape_elf.c) opens the output without O_TRUNC/unlink and writes over it; the full pipeline
publishes a new file.

## 5. CONTRACT (link): `compiler x.c -shared -o lib.so` without `-fPIC` succeeds by the tape path (rc 0) where `--no-tape` fails (rc 1, a link error) and clang+ld fail too

Repro: findings/driver/shared-without-fpic-links.c

```c
int g = 3; static int s = 4; int one(void){ return g + s; } int two(void){ return one(); }
```

```
$ ./compiler-release two.c -shared -o t2.so; echo $?
0
$ ./compiler-release --no-tape two.c -shared -o n2.so; echo $?
link-foreign: executable writing failed: unrelocatable fixup (dynamic relocation) (atom 0, symbol 0, fixup 16, value 0, limit 0)
1
$ clang two.c -shared -o c2.so; echo $?
/usr/bin/ld: ... relocation R_X86_64_PC32 against symbol `g' can not be used when making a shared object; recompile with -fPIC
1
```

Even `int one(void){ return 1; }` alone differs (tape 0; `--no-tape` 1: its object's `.rela.eh_frame` has `R_X86_64_PC32 one + 0`
against the preemptible global, the tape object's names `.text + 0`). The tape `.so` works (`clang m.c ./t2.so && ./a.out` prints
`7 7`): the path reaches every external-linkage object through `@GOTPCREL` and calls through `@PLT` whatever `-fPIC` says, so its
non-PIC objects are accidentally fit for `-shared`.
Contract it breaks: docs/commands/driver.md "A plain -c's paths": "The command's result stays the link's it had ... Three rules keep
a link of the path's objects from passing where the kept links' fails". This is a fourth way: the exit status and stderr of the
same command differ between the path and `--no-tape`. `BUSTER_TEST_TAPE_BAILS` logs nothing (the unit is kept and linked).
With `-fPIC` all three succeed. Not documented; no issue searched specifically.


## 6. INCONSISTENCY (`-S`): a symbol whose name begins with `$` is printed bare, and the `-S` text does not assemble (the `-c` object of the same unit is right)

Repro: findings/driver/S-dollar-symbol.c (`$` in identifiers is the default, `-fdollars-in-identifiers`)

```c
int $x = 2; static int $s = 3;
int $f(int a){ return a + $x + $s; }
int g(void){ return $f(1); }
int *p(void){ return &$x; }
int (*q(void))(int){ return $f; }
int main(void){ return g() + *p() + q()(1) - 14; }
```

```
$ ./compiler-release -c d.c -o d.o && clang d.o -o d.exe && ./d.exe; echo $?      # kept by the path; the object is right
0
$ ./compiler-release -S d.c -o d.s; echo $?
0
$ grep -n '\$[a-z]' d.s | head -5
4:	.globl $f
13:	mov $x@GOTPCREL(%rip), %rax
16:	add $s(%rip), %r10d
31:	call $f@PLT
55:	mov $f@GOTPCREL(%rip), %rax
$ clang -c d.s -o ds.o
d.s:13:17: error: unexpected token in argument list
d.s:16:8: error: unexpected token in argument list
d.s:31:2: error: unknown use of instruction mnemonic without a size suffix
$ as d.s -o ds2.o
d.s:13: Error: junk `(%rip)' after expression
d.s:16: Error: junk `(%rip)' after expression
d.s:31: Error: operand size mismatch for `call'
```

clang's own `-S` writes `addl ($x)(%rip), %eax` / `callq ($f)`; a quoted name works in both assemblers too (`mov "$x"@GOTPCREL(%rip), %rax`
and `call "$f"@PLT` assemble with clang and GNU as 2.42, `nm` shows `T $f`, `U $x`).
Boundary: `$` inside or at the end of a name is fine (`a$b`, `f$`: `-S` text assembles, links, runs 0); a lone `$` name fails the same
way (`mov $@GOTPCREL(%rip), %rax`); an undefined `extern int $e` too; an asm label `__asm__("$n")` too. Names that need quoting for
other reasons (a space, `+`, `"`, a leading digit, `f@plt`, non-ASCII) are quoted and round-trip. `--no-tape -S` prints the same
bare form (`mov $x(%rip), %ecx`), so this is the shared name printer, not the tape sink alone; the tape path keeps the unit and
prints through it.
Docs: docs/commands/driver.md:746 "`-S` writes each C source's assembly ...: GNU as's AT&T syntax, which assembles into the object
`-c` writes"; GNU as refuses this text, and nothing excludes `$` names. Issue search
(`dollar identifier assembly`, `assembly output symbol name quoted`): only #272 (a preprocessor matter, closed).
Suspected cause: `assembly_plain_name` (src/buster/compiler/assembly_output.c:307) counts `$` as a plain byte for symbol names at any
position ("GNU as also accepts `$`"); as an operand's first byte AT&T syntax reads it as the immediate marker.

## 7. INCONSISTENCY (`-v`): `-c -v` prints nothing when the tape path keeps the unit; `--no-tape` prints the identification lines

Repro: findings/driver/v-option-silent.c (`int f(void){return 1;}`)

```
$ ./compiler-release -c -v s.c -o s.o; echo "rc=$?"
rc=0
$ readelf -p .comment s.o | grep buster
  [     1]  buster tape
$ ./compiler-release --no-tape -c -v s.c -o sn.o; echo "rc=$?"
buster (development build)
Target: x86_64-pc-linux-gnu
buster: preprocessing s.c
rc=0
```

A unit the path leaves prints the three lines by default too (`_Atomic int z; int g(void){ return z++; }` with `-c -v`), so what
`-v` prints depends on whether the unit is kept. Docs: docs/cc-driver.md:123 "`-v` writes identification, target and integrated-stage information to stderr"; docs/commands/tape.md
says the path takes a command only where the kept path's stderr is the same. `-v` is the only one of ~270 surveyed options whose
stderr differed between the two paths on a kept unit. No issue found (`tape -v verbose`).
Suspected cause: `check_driver_tape_request` (c_checker_driver.c:18671) does not refuse `options->verbose`; the lines come from
`pp_driver_verbose` (c_preprocessor.c:8076), which only the full pipeline's preprocessing calls.

## 8. INCONSISTENCY (`-g`, low): GNU readelf/objdump 2.42 warn on every tape `-g` object's `.debug_info`; the full pipeline's and clang's read cleanly

```
$ ./compiler-release -c -g s.c -o sg.o
$ readelf --debug-dump=info sg.o 2>&1 | grep -i warn | head -1
    <50>   DW_AT_low_pc      :readelf: Warning: Offset into section .debug_addr too big: 0x616c632f
$ objdump --dwarf=info sg.o 2>&1 | grep -ci warn        # also warns
$ ./compiler-release --no-tape -c -g s.c -o sgn.o; readelf --debug-dump=info sgn.o 2>&1 | grep -ci warn
0
$ llvm-dwarfdump --verify sg.o | tail -1
No errors.
```

The tape compile unit DIE has `DW_AT_low_pc` (`DW_FORM_addrx`) before `DW_AT_addr_base`, and its inline `DW_FORM_string` bytes come
first; binutils resolves `addrx` when it meets it, has no base yet, and reads garbage (`0x616c632f` is "/cla" from the producer or
directory string). The full pipeline's CU puts `DW_AT_addr_base` before any `addrx`; clang uses `strx` and the same safe order.
DWARF 5 allows any order, and llvm-dwarfdump, gdb 15 (`bt`, `info locals`, `ptype` on ~70 variables) and `llvm-dwarfdump --verify`
on 500 kept units are clean, so this is a tool-compatibility gap, not invalid DWARF. Seen with every `-g` object the path keeps.

## 9. INCONSISTENCY (low): tape objects have no `STT_FILE` symbol; `--no-tape` and clang objects have one

```
$ readelf -sW s.o | grep -c FILE          # tape
0
$ readelf -sW sn.o | grep FILE            # --no-tape (clang: the same line)
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS s.c
```

Effect: `nm -l`/linker maps/`readelf -s` of a linked program no longer group the path's local symbols under their file; two units'
equal-named statics cannot be told apart in the symbol table without `-g`. Not mentioned in docs/commands/tape.md or
docs/tape-path.md (grep `STT_FILE`, `FILE symbol`: nothing).

## Notes: seen on both paths (not the tape path's own; one line each, all reproduced)

- A VLA has no bound in the DWARF of either path (`int vla[n]`: gdb `print vla` is empty, `print sizeof(vla)` "optimized out",
  type `int []`); clang gives the bound through an artificial variable.
- Dependency rules list each file once per device+inode on both paths (c_tape_front.c:10944 `front_dependency_observe`): a header
  reached as `inc/b.h` and `sub/../inc/b.h`, or through a symlink or hard link of another name, appears under its first spelling
  only; clang 23 lists each spelling. Byte-identical between the paths in ~80 commands.
- `-mno-sse2` with `double` code and `-mno-80387` with `long double` code are accepted silently by both paths (clang errors).

## 10. MISCOMPILE (several files in one command): a header cached by the lane is replayed for a later unit whose macros differ; the later unit gets the first unit's expansion (wrong strings, wrong constants), silently and run-to-run nondeterministically

Repro: findings/driver/lanes-header-replay/{h.h,a.c,b.c}

```c
/* h.h */
#define HSTR_(x) #x
#define HSTR(x) HSTR_(x)
static const char version[] = "v" HSTR(VERSION_MAJOR) "." HSTR(VERSION_MINOR);
#define HPICK(a, b, ...) b
#define HCOMMA_1 ,
#define HCAT_(a, b) a##b
#define HCAT(a, b) HCAT_(a, b)
#define HIS__(...) HPICK(__VA_ARGS__, 0)
#define HIS_(c) HIS__(c 1, 0)
#define HIS(x) HIS_(HCAT(HCOMMA_, x))   /* the kernel's IS_ENABLED idiom */
static const int feature_enabled = HIS(FEATURE);
/* a.c (the longer file: a lane compiles its units largest first) */
#include "h.h"
int a_first(void) { return version[0] + feature_enabled; }
/* b.c */
#define VERSION_MAJOR 3
#define VERSION_MINOR 14
#define FEATURE 1
#include "h.h"
int printf(const char *, ...);
int main(void) { printf("%s feature=%d\n", version, feature_enabled); return 0; }
```

```
$ ./compiler-release -c --lanes 1 a.c b.c; echo rc=$?; readelf -p .comment b.o | grep buster
rc=0
  [     1]  buster tape
$ clang a.o b.o -o p && ./p
vVERSION_MAJOR.VERSION_MINOR feature=0                 <-- wrong
$ ./compiler-release -c a.c; ./compiler-release -c b.c; clang a.o b.o -o p && ./p      # the same units, one command each
v3.14 feature=1
$ ./compiler-release -c --no-tape --lanes 1 a.c b.c; clang a.o b.o -o p && ./p
v3.14 feature=1
$ clang -c a.c b.c; clang a.o b.o -o p && ./p
v3.14 feature=1
$ for i in 1 2 3 4 5 6 7 8; do ./compiler-release -c a.c b.c; clang a.o b.o -o p; ./p; done | sort | uniq -c   # default lanes (4 cores)
      3 v3.14 feature=1
      5 vVERSION_MAJOR.VERSION_MINOR feature=0
```

Expected: `v3.14 feature=1` every time; no diagnostics, exit status 0 and a "buster tape" object in the wrong case. With the default
lane count the result depends on which lane takes which file, so the same command gives different objects from run to run.
Boundary (all `--lanes 1`, b.c after a.c in the lane):
- wrong too: `--tape-pipe`, `-fPIC -O2`, `-funsigned-char -ffreestanding`, `-std=c99`, the link in one command
  (`compiler --lanes 1 a.c b.c -o p4; ./p4` prints the wrong line), three files (`a.c b.c b2.c`), the defines coming from a
  `#include "config.h"` instead of the preamble, or standing after a declaration; `HSTR(TWICE(MODE))` gives `((MODE) * 2)` for
  `((3) * 2)`;
- right: `-g` (the debug variant takes no lane cache), `-S`, one unit per command, a.c with `VERSION_MAJOR` defined to another
  value (the changed definition is seen: `#define MODE 1` then `#define MODE 2` gives "2"), the header testing the name in a
  directive (`#ifdef MODE`), and the name reaching the output as a token (`#define HID(x) x` / `int v = HID(MODE);` with a
  variable `MODE` in a.c and a macro in b.c gives the macro's value).
So the stale case is: a name that is NOT a macro in the unit that records the header, used in the header only as a macro argument
that ends in `#` or `##` (after its pre-expansion), and a macro in a later unit of the same lane.
Found by a generator (driver/lanes/gen.py + run.sh: 24 files a seed, shared headers, mutated preambles; multi-file objects against
one-file objects and clang's run): 2 of 91 seeds hit this one (`H10_VAL=82` for `51`).
Docs: c_tape_cache.c's header promises "100% byte-identical .o output"; docs/commands/tape.md and docs/tape-path.md do not describe
the lane cache (grep `lane cache`, `per-lane`: nothing). Issues: #4611 (open, the cache's scaling) only; nothing on wrong output.
Suspected cause: Layer 5's header record (`TapeHeaderRec`, c_tape_front.c:12207-12412) keeps a dependency for names a directive
tests (`front_hrec_read_exist_id/_str`), for simple macros lexed (`front_hrec_note_lexed_names`: only names that ARE macros) and
for identifiers that survive as tokens (`BUSTER_HIDENT_TOKEN`); an identifier that is not a macro and is consumed by `#` or `##`
inside an argument leaves none, so the slice is replayed for a unit that defines it. Came with commit 3c505f75 (2026-12-09,
"6-layer persistent lane cache").

## 11. MISCOMPILE (several files in one command): text the front makes (`__LINE__`, `__COUNTER__`, a paste, a stringification) is followed by an earlier unit's stale bytes: wrong symbol names and wrong strings in the later unit

Repro: findings/driver/lanes-stale-scratch/{a.c,b.c}

```c
/* a.c (longer: compiled first) */
#define STR_(x) #x
#define STR(x) STR_(x)
#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
int CAT(first_, 1234567) = 1;
const char *where_a = STR(CAT(77777777, 88888888));
/* b.c */
int printf(const char *, ...);
#define STR_(x) #x
#define STR(x) STR_(x)
#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
int CAT(unique_, __LINE__) = 1;
extern int unique_6;
int main(void) { printf("%s %d\n", "b.c:" STR(__LINE__), unique_6); return 0; }
```

```
$ ./compiler-release -c --lanes 1 a.c b.c; echo rc=$?; nm b.o
rc=0
0000000000000000 T main
                 U printf
                 U unique_6
0000000000000000 D unique_6irunique_567            <-- should be unique_6
$ clang a.o b.o -o p
(.text+0xe): undefined reference to `unique_6'
$ ./compiler-release -c b.c -o b1.o; nm b1.o | grep unique; clang a.o b1.o -o p1 && ./p1
0000000000000000 D unique_6
b.c:8 1
$ ./compiler-release -c --no-tape --lanes 1 a.c b.c; nm b.o | grep unique
0000000000000000 D unique_6
```

A first cut of the same pair (b.c of six lines, `const char *where_b = "b.c:" STR(__LINE__);` on line 6) gave the string `b.c:688`
for `b.c:6` and the symbol `unique_5irunique_567` for `unique_5`. Other shapes seen: glibc's `assert` stringified
(`__assert_fail ("1", "u12.c", 110iz, ...)` for `110`), `CAT(v_, __COUNTER__)` defining `v_02` for `v_0`, `int CAT(v_, L())`
with `#define L() __LINE__` defining `v_72` for `v_7`. A plain `__LINE__` (not pasted, not stringified) keeps its value.
Boundary: deterministic with `--lanes 1` in either command order (the lane takes the longer file first); with the default lanes,
`-c a.c b.c` is wrong in about half the runs (which lane takes which file); also wrong with `-Wall`, `--tape-pipe`, `--tape`;
right with `-g` (no lane cache), `-S`, the link in one command for this pair, and one unit per command.
Found by the same generator: 7 units in 4 of 91 seeds.
Suspected cause: `front_scratch` (c_tape_front.c:3954) hands out pieces of a 32 KB chunk "each followed by zero bytes, so a piece
can be lexed where it lies", which holds for a fresh mapping; with the lane cache the heap is reused and `front_text_alloc`
(c_tape_front.c:998) zeroes only the chunk's two pads, so a made token's spelling runs on into the bytes an earlier unit left
there (a pp-number or identifier continues through them) when a `##` or `#` rereads it.

## 12. CONTRACT (`-Wall` variant): `-Wuninitialized` is missed where a write stands earlier in the text but cannot reach the read; with `-Werror` the path writes a unit the full pipeline refuses

Repro: findings/driver/wall-uninitialized-dead-write.c (ten functions; silent without `-Wall` on both paths)

```c
#define DEBUG 0
void take(int *);
int dead_if(void)        { int x; if (DEBUG) x = 1; return x; }
int after_goto(void)     { int x; goto l; x = 1; l: return x; }
int cleanup(int c)       { int x; if (c) goto out; return 0; x = 1; out: return x; }
int after_return(int c)  { int x; if (c) { return 0; x = 1; } return x; }
int after_break(void)    { int x; for (;;) { break; x = 1; } return x; }
int before_case(int c)   { int x; switch (c) { x = 1; case 1: break; } return x; }
int in_typeof(void)      { int x; __typeof__(x = 1) y = 0; return x + y; }
int short_circuit(void)  { int x; (void)(1 || (x = 1)); return x; }
int dead_address(void)   { int x; if (0) take(&x); return x; }
```

```
$ ./compiler-release -c -Wall f.c -o t.o; echo rc=$?; readelf -p .comment t.o | grep -c 'buster tape'
rc=0                                     (no output)
1
$ ./compiler-release -c -Wall --no-tape f.c -o n.o 2>&1 | grep -c warning:        # clang -Wall: 9 too
9
f.c:4:60: warning: variable 'x' is uninitialized when used here [-Wuninitialized]   (and so on, one a function)
$ ./compiler-release -c -Wall -Werror f.c -o t.o; echo rc=$?
rc=0
$ ./compiler-release -c -Wall -Werror --no-tape f.c -o n.o 2>/dev/null; echo rc=$?
rc=1
```

The same with `-Wuninitialized` alone, `-Wall -Wextra`, and `-Wall -Wextra -Werror=uninitialized` (tape rc 0, kept; `--no-tape`
rc 1, 9 errors). Each function alone gives the same three-way result (driver/wall/w3: 29 of 48 such shapes are kept silently
where `--no-tape -Wall` and clang both print `-Wuninitialized`: also `while (0) x = 1;`, `for (; 0;)`, `if (1) {} else x = 1;`,
`0 && (x = 1)`, `0 ? (x = 1) : x`, `_Generic(0, int: 0, default: x = 1)`, a write after `continue`, after `break` in a `do`,
`if (c && 0)`, `if (sizeof(int) == 1)`, `if (OFF)` of an enum constant 0, `if (0) x++;`, `if (0) ({ x = 1; });`, a pointer and a
double the same way).
Expected: the unit leaves the path (the contract of docs/commands/tape.md "-Wall (#4250)": the variant "leaves a unit wherever a
warning -Wall turns on could be printed").
Boundary: a read with no write anywhere before it in the text leaves correctly ("a local object read before anything writes it
(-Wuninitialized)"); `int x; if (c) x = 1; return x;` is silent on both paths (the full pipeline has no -Wsometimes-uninitialized).
Suspected cause: c_tape_wall.c's rule is textual ("a plain scalar automatic object read before anything writes it ... in the order
the path compiles, which is the text's", c_tape_wall.c:18-22; `tape_wall_used` clears `BUSTER_TAPE_WALL_UNSET` at the first write
or address-of it compiles, wherever it stands), while the full pipeline's flow analysis discards writes on paths that never reach
the read (unreachable code, a constant-false branch, an unevaluated operand). No issue found (`Wuninitialized tape Wall`).

## 13. CONTRACT (plain `-c`): a shift of constants converted to `_Bool` is kept silently; the full pipeline and clang warn by default (`-Wtautological-constant-compare`), and with `-Werror` they refuse the unit the path writes

Repro: findings/driver/shift-constant-to-bool.c

```c
_Bool g = 1 << 3;
_Bool z = 0 << 3;
struct S { int i; _Bool b; } s = { .b = 4 << 1 };
_Bool ret(void) { return 2 << 1; }
int take(_Bool);
int arg(void) { return take(1 << 2); }
void store(_Bool *p) { *p = 1 << 2; }
int negated(void) { return !(1 << 3); }
```

```
$ ./compiler-release -c f.c -o t.o; echo rc=$?; readelf -p .comment t.o | grep -c 'buster tape'
rc=0                                     (no output)
1
$ ./compiler-release -c --no-tape f.c -o n.o 2>&1 | grep -c warning:           # clang: the same 7
7
f.c:2:11: warning: converting the result of '<<' to a boolean always evaluates to true [-Wtautological-constant-compare]
$ ./compiler-release -c -Werror f.c -o t.o; echo rc=$?
rc=0
$ ./compiler-release -c -Werror --no-tape f.c -o n.o 2>/dev/null; echo rc=$?      # clang -Werror: 1
rc=1
```

Boundary: as a condition the path leaves correctly (`if (1 << 3)`, `1 << 3 ? 1 : 2`: "a truth clang knows: an address, a
conditional of nonzero constants, a shift of constants"); kept wrongly in 16 of 23 shapes tried (driver/wall/w6): an initializer
(global, local, static, array element, designated member, compound literal), a return, an argument, an assignment, a bit-field
store, a conditional's arm, `1u <<`, `1L << 40`, an enum constant or a macro as the operand, and under `!`. `(_Bool)(1 << 3)` (a
cast) is quiet everywhere.
Suspected cause: the path's rule lives where a value becomes a branch (c_tape_expr.c:5669, 5764); a conversion to `_Bool` by
assignment, initialization, argument or return, and the operand of `!`, do not ask it. docs/commands/tape.md:1921 lists the
`-Wtautological-constant-compare` cases the path knows (comparisons of a truth with 0 or 1), not this one. No issue found.

## 14. CONTRACT (`-Wall` variant): `-Wint-in-bool-context` is missed where a signed `<<` is converted to `_Bool` other than by a condition

Repro: findings/driver/wall-shift-to-bool.c (silent without `-Wall` on both paths)

```c
#include <stdbool.h>
struct S { int i; bool b; };
bool ret(int a) { return a << 1; }
int init(int a) { bool x = a << 1; return x; }
void assign(struct S *s, int a) { s->b = a << 1; }
int take(bool);
int arg(int a) { return take(a << 1); }
struct S member(int a) { return (struct S){ .b = a << 1 }; }
int arm(int a, int c) { bool x = c ? a << 1 : 0; return x; }
```

```
$ ./compiler-release -c -Wall f.c -o t.o; echo rc=$?          # kept ("buster tape"), no output
rc=0
$ ./compiler-release -c -Wall --no-tape f.c -o n.o 2>&1 | grep -c warning:     # clang -Wall: the same 6
6
f.c:4:28: warning: converting the result of '<<' to a boolean; did you mean to compare with '0'? [-Wint-in-bool-context]
$ ./compiler-release -c -Wall -Werror f.c -o t.o; echo rc=$?                    # --no-tape and clang: rc=1
rc=0
```

Boundary: `if (a << b)`, `a << 1 ? 3 : 4`, `!(a << 1)`, `(a << b) && c`, `while (1 << n)` leave correctly ("a << whose value is a
truth (-Wint-in-bool-context)"); 20 of 22 conversion shapes are kept wrongly (driver/wall/w5 `ibc_*`: initializers, assignments
through a pointer or to a member or bit-field, arguments to a prototype's `_Bool` parameter (also through a function pointer and
before a `...`), returns, a typedef of `_Bool`, `long`, a macro's shift).
Suspected cause: `tape_wall_truth` (c_tape_wall.c:1488) is asked only where a value becomes a truth for a branch or a logical
operator (c_tape_wall.c:29 "a << whose value is a truth"); the conversions to `_Bool` don't ask it. No issue found.

## 15. CONTRACT (`-Wall` variant): `-Wchar-subscripts` is missed for a plain `char` bit-field used as a subscript

Repro: findings/driver/wall-char-subscript-bitfield.c

```c
struct B { char c : 4; };
int a[256];
int get(struct B b) { return a[b.c]; }
void set(struct B *b) { a[b->c] = 1; }
```

```
$ ./compiler-release -c -Wall f.c -o t.o; echo rc=$?          # kept ("buster tape"), no output; the same with -Wchar-subscripts alone
rc=0
$ ./compiler-release -c -Wall --no-tape f.c -o n.o 2>&1 | grep warning:        # clang -Wall: the same 2
f.c:4:31: warning: array subscript is of type 'char' [-Wchar-subscripts]
f.c:5:28: warning: array subscript is of type 'char' [-Wchar-subscripts]
$ ./compiler-release -c -Wall -Werror f.c -o t.o; echo rc=$?                    # --no-tape and clang: rc=1
rc=0
```

Boundary: an ordinary `char` object, member, `*p`, call result, typedef, `c++`, `(c)`, `c[a]` leave correctly; `signed char` and
`unsigned char` bit-fields are quiet everywhere; kept wrongly for `char c : 3`, `: 8`, `const char`, a typedef of char, through
`->`, in a union, a nested or anonymous struct, reversed (`b.c[a]`), on a pointer base, as an assignment's target (10 of 12 shapes).
Suspected cause: `tape_wall_index` (c_tape_wall.c:1473) compares the operand's type with plain char; a bit-field's value is
already its promoted `int` there.

Also seen in the same batch, not clang's: `for (int i = 0; i < n; ) { __asm__("incl %0" : "+r"(i)); g(); }` is
`-Wfor-loop-analysis` in the full pipeline (it does not count the asm operand as a change; clang is quiet), and the variant keeps
the unit silently: a kept unit the full pipeline warns on, through the full pipeline's own false positive.

## 16. CONTRACT (`-Wall` variant): `-Wself-assign` is missed when the assignment's target is parenthesized

Repro: findings/driver/wall-self-assign-parenthesized.c

```c
int g;
void lhs(int x) { (x) = x; }
void both(int x) { (x) = (x); }
void global(void) { (g) = g; }
void pointer(int *p) { ((p)) = p; }
```

```
$ ./compiler-release -c -Wall f.c -o t.o; echo rc=$?          # kept ("buster tape"), no output
rc=0
$ ./compiler-release -c -Wall --no-tape f.c -o n.o 2>&1 | grep -c 'Wself-assign'    # clang -Wall: 4 too
4
$ ./compiler-release -c -Wall -Werror f.c -o t.o; echo rc=$?                           # --no-tape and clang: rc=1
rc=0
```

Boundary: `x = x`, `x = (x)`, `g = g`, `p = p`, in a comma, a `for`'s init, a condition, a statement expression all leave
correctly ("an assignment of a name to itself (-Wself-assign)", c_tape_wall.c:269); only a parenthesized TARGET is kept (5 of 5
shapes; `(y, x) = x` and a macro's `(v) = x` are not valid or quiet). Possibly the side effect of the "(n) = rule" docs/commands/
tape.md describes for macros ("a macro's assignment to its argument"), applied to a hand-written `(x) = x`.

## 17. CONTRACT (`-Wall` variant): `-Wtautological-bitwise-compare` is missed for `x | nonzero` under `!` and as an operand of `&&` or `||`

Repro: findings/driver/wall-bitwise-or-truth-operand.c

```c
enum { FLAG = 4 };
void work(void);
int negated(int x) { return !(x | 2); }
int negated_enum(int x) { return !(x | FLAG); }
int and_rhs(int x, int y) { return y && (x | 2); }
int or_lhs(int x, int y) { return (x | 2) || y; }
void loop(int x) { do { work(); } while (!(x | 1)); }
```

```
$ ./compiler-release -c -Wall f.c -o t.o; echo rc=$?          # kept ("buster tape"), no output
rc=0
$ ./compiler-release -c -Wall --no-tape f.c -o n.o 2>&1 | grep -c 'Wtautological-bitwise-compare'   # clang -Wall: 5 too
5
f.c:5:34: warning: bitwise or with non-zero value always evaluates to true [-Wtautological-bitwise-compare]
$ ./compiler-release -c -Wall -Werror f.c -o t.o; echo rc=$?                           # --no-tape and clang: rc=1
rc=0
```

Boundary: `if (x | 1)`, `if (x | FLAG)` of a macro, `(x | 2) ? 1 : 0`, `while (x | 1)`, `for (; x | 1;)` leave correctly ("a | of a
nonzero constant whose value is a truth (-Wtautological-bitwise-compare)"); kept wrongly in 11 of 16 shapes (driver/wall/w8
`bn_*`): under `!` (also `!!`, in an `if`, with an enum constant, reversed `2 | x`, unsigned, doubly parenthesized), as the right
operand of `&&`, the left of `||`, and a `do`'s condition under `!`.
Suspected cause: `tape_wall_truth` (c_tape_wall.c:1488) reads `BUSTER_TAPE_LAST_WALL_OR` only where a statement's condition or a
conditional takes the value; `!` and the logical operators' operands don't ask (the `<<` shape of -Wint-in-bool-context is asked
there, the `|` shape is not).

Known and documented, seen again (not new): a loop's `;` body followed by a statement on its line (`-Wempty-body`,
docs/commands/tape.md "a known gap of #4331"); `a[0] == a[0]` and `s->a == s->a` (`-Wtautological-compare`: "not yet a
subscript's element or a member through a pointer", docs/commands/tape.md:1493).

## 18. CONTRACT (plain `-c`): `-Wsizeof-array-div` is missed for an array with external linkage named in a function body

Repro: findings/driver/sizeof-array-div-external-array.c

```c
struct P { int x, y; };
int table[4];
extern int other[8];
struct P points[4];
int count(void) { return sizeof(table) / sizeof(short); }
int count_extern(void) { return sizeof other / sizeof(long); }
int count_struct(void) { return sizeof(points) / sizeof(int); }
int sum(void) { int s = 0; for (unsigned i = 0; i < sizeof(table) / sizeof(short); i++) s += i; return s; }
```

```
$ ./compiler-release -c f.c -o t.o; echo rc=$?          # kept ("buster tape"), no output
rc=0
$ ./compiler-release -c --no-tape f.c -o n.o 2>&1 | grep -c 'Wsizeof-array-div'      # clang: 4 too
4
f.c:6:40: warning: expression does not compute the number of elements in this array; element type is 'int', not 'short' [-Wsizeof-array-div]
$ ./compiler-release -c -Werror f.c -o t.o; echo rc=$?                               # --no-tape and clang: rc=1
rc=0
```

Boundary: the path has the rule and leaves correctly ("a sizeof division using the wrong array element size
(-Wsizeof-array-div)") for a local array, a `static` local, a file-scope `static int a[4]`, and at file scope (an initializer, a
`_Static_assert`, a `case`); it is skipped only for `int a[4];` / `extern int a[4];` (external linkage) named inside a function:
10 of 10 such shapes (driver/wall/w10: divisor `short`, `long`, `char`, a struct, a typedef, `sizeof(b[0])`, `sizeof(*p)`, without
parentheses, through a macro, a VLA).
Suspected cause: c_tape_expr.c:5381-5384 asks `tape_cc_sizeof_division` only when the numerator's `sizeof` recorded its object's
type (`op.b != 0`); an external object named in a function body apparently does not record it. No issue found; not in the docs'
gap lists (grep `sizeof-array-div`: nothing).

## Notes added at the end of the hunt (both paths the same; one line each, reproduced)

- Several files, one of which has a fatal error (`#include` of a missing file): the units after it in the command line print no
  diagnostics at all, by the path and by `--no-tape` alike (driver/lanes seeds 1106, 3041: 76 lines of other units' errors
  missing against one compile a file); clang prints every file's.
- `-Wall` groups the full pipeline does not implement, so both paths are silent where clang warns (driver/wall w2, w4, w9):
  an unused `static inline` function in the main file, `-Wunneeded-internal-declaration`, `-Wsometimes-uninitialized`,
  an uninitialized struct copied, a static only ever set, `-Wbitwise-op-parentheses` (`a | b & c`), `-Wmissing-braces`,
  `-Winfinite-recursion`, `-Wbool-operation`, `-Warray-parameter`, `-Wstring-concatenation`, `-Wnull-pointer-arithmetic`,
  `-Wignored-qualifiers`, `-Wmissing-field-initializers`.

## What the batteries were (for whoever reruns them)

- driver/lanes/gen.py, gen2.py, gen3.py + run.sh, run2.sh, run3.sh: N files a seed with mutated `#define`/`#include` preambles
  over 21-34 small headers; `-c --lanes 1` of all against one compile a file (bytes), against `--no-tape` and clang (the linked
  program's output). 91 seeds (gen.py) gave findings 10 and 11; 81 seeds of gen3.py (which avoids both) plus 34 more under
  `-Wall`, `-fPIC -funsigned-char -std=gnu99` and `--tape-pipe` were clean but for the fatal-error note above.
- driver/wall/w1..w10 (+ rw.sh; w9 through driver/runf.sh with per-file flags): about 980 one-function probes under `-Wall`,
  `-Wall -Wextra` and plain, th.sh's verdict each.
