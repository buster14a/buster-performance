# Area `abi`: calls, aggregates, layout, static data, object files

Compiler: `build/tapehunt/compiler-release`; clang 23.1.8; gcc 13.3.0 (where quoted).
Two-file probes are one `.c` with a `-DCALLER` and a `-DCALLEE` half; `findings/abi/interop.sh FILE.c` builds each half
with the tape path (`t`), `--no-tape` (`n`) and `clang -O0` (`c`), links every pair and prints each program's output.
Every tape object named below was checked `kept` (`BUSTER_TEST_TAPE_BAILS` file empty, `.comment` has "buster tape").

## 1. MISCOMPILE (ABI): a function returning an empty struct gets a hidden result pointer

Repro: `findings/abi/empty-struct-return.c`

```c
struct E {};
struct E f(int a, long b);
extern int r;
/* CALLER */ int r; int main(void) { struct E e = f(7, 9); (void)e; printf("%d\n", r); return r != 3; }
/* CALLEE */ struct E f(int a, long b) { struct E e; r = (a == 7) + 2 * (b == 9); return e; }
```

```
$ findings/abi/interop.sh findings/abi/empty-struct-return.c
caller=t callee=t: 3 [rc=0]
caller=t callee=n: 0 [rc=1]
caller=t callee=c: 0 [rc=1]
caller=n callee=t: 2 [rc=1]
caller=n callee=n: 3 [rc=0]
caller=n callee=c: 3 [rc=0]
caller=c callee=t: 0 [rc=1]
caller=c callee=n: 3 [rc=0]
caller=c callee=c: 3 [rc=0]
```

Expected: 3 everywhere. The tape callee reads `a` from `%esi` and `b` from `%rdx` and stores `%rdi` as a result
pointer (`mov %rdi,-0x8(%rbp); mov %esi,-0x10(%rbp); mov %rdx,-0x18(%rbp)`); the tape caller passes
`lea 0x0(%rbp),%rdi; mov $7,%esi; mov $9,%edx`. clang, gcc and the full pipeline return nothing (the record has no
class) and pass `a` in `%edi`, `b` in `%rsi`.

Boundary: only a result of size 0 (`struct E {}`, `struct { int z[0]; }`, `union {}`); an empty struct as a
*parameter* is skipped correctly (`int g(struct E e, int a)` reads `a` from `%edi`).
Cause: `c_tape_types.c:6765` `record->abi = f->memory || size > 16u || size == 0 ? BUSTER_TAPE_ABI_MEMORY : f->abi;`
- a result whose class is MEMORY is returned through a hidden pointer.
No issue found (searched "empty struct return tape"); tape.md has no line on records of size 0.

## 2. MISCOMPILE (ABI): a record of 16 bytes or fewer with an empty-struct member is passed and returned in memory

Repro: `findings/abi/empty-struct-member.c`

```c
struct E {};
struct S { int m0; struct E m1; float m2; double m3; };
struct T { struct E e; long a; };
struct U { long a; struct E e; };
struct V { double a; struct E e[2]; };
int f(struct S p); int g(struct T p); int h(struct U p); int k(struct V p); struct U m(long x);
```

```
$ findings/abi/interop.sh findings/abi/empty-struct-member.c
caller=t callee=t: 7 5 6 9 8 [rc=0]
caller=t callee=n: 0 1 1 0 889058230278 [rc=0]      (garbage)
caller=t callee=c: 0 1 1 0 889058230278 [rc=0]
caller=n callee=t:  [rc=139]                         (SIGSEGV: m() writes through a result pointer nobody passed)
caller=n callee=n: 7 5 6 9 8 [rc=0]
caller=n callee=c: 7 5 6 9 8 [rc=0]
caller=c callee=t:  [rc=139]
caller=c callee=n: 7 5 6 9 8 [rc=0]
caller=c callee=c: 7 5 6 9 8 [rc=0]
```

Expected `7 5 6 9 8` everywhere (gcc agrees with clang: `gcc` caller + clang callee and the reverse print it).
The tape callee `f` reads its parameter from `0x10(%rbp)` (the stack) where clang passes it in `%rdi` and `%xmm0`.
Cause: the empty member's own class is MEMORY (finding 1's line), and `tape_cc_abi_merge` (`c_tape_types.c:5808`,
`if (inner == BUSTER_TAPE_ABI_MEMORY ...) ok = false`) makes every record that holds one memory's.
Sibling shapes that fail the same way: the empty struct first, last, in the middle, as an array `struct E e[2]`.

## 3. MISCOMPILE (ABI, clang's rule): a struct with a flexible array member is passed in registers; clang and the full pipeline pass it in memory

Repro: `findings/abi/flexible-array-record-by-value.c`

```c
struct F { unsigned short m0; double fam[]; };
struct G { int m0; char fam[]; };
int f(struct F p); int g(struct G p, int x); struct G h(int x);
```

```
$ findings/abi/interop.sh findings/abi/flexible-array-record-by-value.c
caller=t callee=t: 7 94 5 [rc=0]
caller=t callee=n:  [rc=139]
caller=t callee=c:  [rc=139]
caller=n callee=t: 1 44 <garbage> [rc=0]
caller=n callee=n: 7 94 5 [rc=0]
caller=n callee=c: 7 94 5 [rc=0]
caller=c callee=t: 1 <garbage> 0 [rc=0]
caller=c callee=n: 7 94 5 [rc=0]
caller=c callee=c: 7 94 5 [rc=0]
```

clang's `X86_64ABIInfo::classify` leaves a record whose `hasFlexibleArrayMember()` in class MEMORY, and the full
pipeline does the same; the tape path classes the record by its other members (`mov %rdi,-0x10(%rbp)` in `f`).
gcc 13 agrees with the tape path here (gcc and clang differ: `gcc` caller + tape callee prints `7 94 5`), so this is
"clang's behaviour, and the full pipeline's" rather than the psABI's letter - but a kept unit and a left unit of one
program now disagree with each other.
Cause: `c_tape_types.c:6759-6765`: `flexible` sets only `BUSTER_TAPE_TYPE_FLEXIBLE`; `record->abi` ignores it.

## 4. MISCOMPILE (layout): a zero-width bit-field in a packed struct doesn't align the next member

Repro: `findings/abi/packed-zero-width-bitfield.c`

```c
struct __attribute__((packed)) S1 { char c; unsigned : 0; char d; };
struct __attribute__((packed)) S2 { char c; long : 0; char d; };
struct __attribute__((packed)) S0 { long m0; unsigned m1_0 : 16; unsigned : 0; unsigned m1_2 : 17; int m2; };
struct S3 { char c; long : 0; char d; };
printf("%zu %zu %zu %zu\n", sizeof(struct S1), sizeof(struct S2), sizeof(struct S0), sizeof(struct S3));
printf("%zu %zu %zu\n", offsetof(struct S1, d), offsetof(struct S2, d), offsetof(struct S3, d));
```

```
$ compiler-release -c -w packed-zero-width-bitfield.c -o t.o && clang t.o -o t && ./t
2 2 17 9
1 1 8
$ compiler-release --no-tape -c -w ... ; clang -O0 ... ; clang -O2 ...        (all three)
5 9 19 9
4 8 8
```

`packed` does not apply to a zero-width bit-field: clang (and gcc, and the full pipeline) still round the offset up to
the field's type's alignment. The tape path's packed layout (`tape_cc_packed_bitfield`, called at
`c_tape_types.c:6922` with `width == 0`) only ends the byte. The unpacked struct `S3` is right.
The same holds under `#pragma pack(1)` (checked: `#pragma pack(1)` + `struct { char c; int : 0; char d; }` gives
sizeof 2 by tape, 5 by clang and --no-tape). Found by the interop generator (a packed struct by value, seed 16).

## 5. MISCOMPILE (ABI): a record holding a packed inner record whose members land off their alignment goes in registers; clang, gcc and the full pipeline pass it in memory

Repro: `findings/abi/packed-inner-record-misaligned-member.c`

```c
#pragma pack(push, 2)
struct S0 { unsigned m0; };
#pragma pack(pop)
struct __attribute__((packed)) N { int a; };
struct S9 { short a, b, c; struct S0 m1; };      // m1.m0, an unsigned, at offset 6
struct X { char c; struct N n; };                // n.a, an int, at offset 1
struct Y { short s; struct N n; long l; };       // n.a at offset 2
struct OK { int i; struct N n; };                // n.a at offset 4: aligned, registers everywhere
struct S9 g(long a); long h(struct S9 a, long b); long k(struct X a, long b); long m(struct Y a, long b); long n(struct OK a, long b);
```

```
$ findings/abi/interop.sh findings/abi/packed-inner-record-misaligned-member.c
caller=t callee=t: 6 7 10 7 17 19 [rc=0]
caller=t callee=n:  [rc=139]
caller=t callee=c:  [rc=139]
caller=n callee=t: 0 0 18 8 140722623368037 19 [rc=0]
caller=n callee=n: 6 7 10 7 17 19 [rc=0]
caller=n callee=c: 6 7 10 7 17 19 [rc=0]
caller=c callee=t: 6240 413663232 9 10 11 19 [rc=0]
caller=c callee=n: 6 7 10 7 17 19 [rc=0]
caller=c callee=c: 6 7 10 7 17 19 [rc=0]
```

(gcc caller + clang callee prints `6 7 10 7 17 19` too.) The tape `h` stores `%rdi`, `%rsi` as the record and reads
`b` from `%rdx`; clang's reads the record at `0x10(%rbp)` and `b` from `%rdi`.
The outer records are ordinary (not packed), so the member-level test at `c_tape_types.c:7029`
(`(packed_member || f->max_align != 0) && offset & (align - 1)`) passes: the inner record's alignment is 1 or 2 and its
offset is a multiple of that. `tape_cc_abi_merge` (`c_tape_types.c:5805-5822`) then treats a record at an offset that
isn't a multiple of 4 as "only bytes and shorts: integer quarters" without looking at where the inner record's
members land. clang's classify recurses with the member's offset and finds the `unsigned`/`int` unaligned -> MEMORY.
Boundary: the inner record must have an alignment below one of its members' (packed, `#pragma pack`, a packed
member) and sit at an offset that misaligns that member; `struct OK` (inner at offset 4) is right. Results too
(`struct S9 g(long)`: the tape callee returns in `%rax:%rdx`, clang's caller passed a result pointer).
Found by the interop generator (gen.py seed 136).

More shapes of the same thing (gen.py seeds 198, 222, 283), `findings/abi/packed-inner-record-misaligned-member-2.c`:
a packed inner record holding a `double` at offset 3 (`struct A { unsigned short a : 16, b : 3; struct
__attribute__((packed)) { double m0; } m1; char m2[4]; }`) and, through the other branch (an offset that IS a
multiple of 4), a `union __attribute__((packed, aligned(4))) { double m0; }` at offset 4 (`struct B`): both 16 bytes,
both in registers on the tape path and in memory for clang and --no-tape.

```
$ findings/abi/interop.sh findings/abi/packed-inner-record-misaligned-member-2.c
caller=t callee=t: 16 16 113 110 [rc=0]
caller=t callee=n: 16 16 131073 513 [rc=0]
caller=t callee=c: 16 16 131073 513 [rc=0]
caller=n callee=t: 16 16 -9223372036854775692 -9223372036854775080 [rc=0]
caller=n callee=n: 16 16 113 110 [rc=0]
caller=n callee=c: 16 16 113 110 [rc=0]
caller=c callee=t: 16 16 -9223231300233383428 140736621392364 [rc=0]
caller=c callee=n: 16 16 113 110 [rc=0]
caller=c callee=c: 16 16 113 110 [rc=0]
```

## 6. CONTRACT: element access through a volatile vector is kept; the full pipeline refuses it ("unsupported")

Repro: `findings/abi/volatile-vector-element.c`

```c
typedef float V4 __attribute__((vector_size(16)));
int main(void) { V4 local = { 1, 2, 3, 4 }; volatile V4 *p = &local; return (int)(*p)[2] - 3; }
```

```
$ compiler-release -c volatile-vector-element.c -o t.o; echo $?          (kept: .comment "buster tape", no bail)
0
$ compiler-release --no-tape -c volatile-vector-element.c -o n.o; echo $?
volatile-vector-element.c:2:88: error: unsupported: element access through volatile vectors
1 error generated.
1
$ clang -c volatile-vector-element.c        (silent; the tape program runs as clang's does)
```

Siblings kept the same way: a volatile global vector `volatile V4 g = {1,2,3,4}; ... g[2]`, a volatile vector member
`struct S { volatile V4 v; } s; ... s.v[3]`. (A volatile *local* vector with an initializer leaves for another reason.)
The program itself is right; the finding is the contract's rule 1 (a kept unit must be one the full pipeline compiles
silently). No issue found (searched "volatile vector element access").

## 7. MISCOMPILE (object file): an object whose flexible array member is initialized gets `sizeof(struct)` as its symbol size

Repro: `findings/abi/flexible-array-symbol-size.c` + `flexible-array-symbol-size.sh`

```c
struct F { int n; int fam[]; };
/* library, -fPIC */  struct F fam = { 3, { 11, 22, 33 } }; int lib_sum(void) { return fam.fam[0] + fam.fam[1] + fam.fam[2]; }
/* executable, -fno-pic */ extern struct F fam; ... printf("%d %d %d %d %d\n", fam.n, fam.fam[0], fam.fam[1], fam.fam[2], lib_sum());
```

```
$ findings/abi/flexible-array-symbol-size.sh
t: 3 0 0 0 0        7: 0000000000000000     4 OBJECT  GLOBAL DEFAULT    6 fam
n: 3 11 22 33 66    3: 0000000000000000    16 OBJECT  GLOBAL DEFAULT    5 fam
c: 3 11 22 33 66    4: 0000000000000000    16 OBJECT  GLOBAL DEFAULT    4 fam
```

The data is all in `.data` (a one-file program prints the right values), but `st_size` is the struct's sizeof (4),
not the object's size (16). The linker's copy relocation for the non-PIC executable copies `st_size` bytes, so the
executable (and, by interposition, the library itself) sees only `n`. Any tool that goes by symbol sizes (nm -S,
`--gc-sections`-style folding, debuggers) sees the short size too. Static objects too (`static struct F sfam = ...`
is LOCAL size 4 by tape, 12 by clang and --no-tape).
Not in tape.md; no issue found (searched "flexible array symbol size").

## 8. MISCOMPILE (link fails): a call of an `always_inline` C99 inline definition stays an undefined reference

Repro: `findings/abi/always-inline-c99-inline-call.c`

```c
__attribute__((always_inline)) inline int a1(int x) { return x + 1; }
int main(void) { return a1(2) - 3; }
```

```
$ compiler-release -c always-inline-c99-inline-call.c -o t.o && clang t.o -o t        (kept; no warning)
/usr/bin/ld: t.o: in function `main': (.text+0x31): undefined reference to `a1'
$ readelf -sW t.o | grep a1
     7: 0000000000000000    22 FUNC    LOCAL  DEFAULT    1 a1
     8: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND a1
$ compiler-release --no-tape -c ... -o n.o && clang n.o -o n && ./n; echo $?     -> 0  (no reference to a1)
$ clang -O0 ... && ./a.out; echo $?                                              -> 0
```

tape.md ("C99 inline definitions", line 1970) says the name's references stay undefined "as clang's are"; that holds
for a plain `inline` definition (clang -O0 calls the external `a1` too), but clang inlines an `always_inline`
function at every level, so its object has no reference and the program links. Same with the `__always_inline__` /
`__inline__` spellings. `static` and `extern inline` forms are fine (`run-same`). Related but different: #4590
(references from code clang -O0 drops).
Note (re-run 2026-12-09): the difference above is for `-c` objects linked by clang. The driver's one-step form
(`compiler-release --no-tape FILE.c -o exe`, its own link) prints `error: undefined reference to 'a1'` and exits 1
as well, while `--no-tape -c` followed by `clang n.o` links and returns 0; the one-step tape run fails the same way
and records the bail "a link of the path's object that failed". So the full pipeline's own one-step link has the
same hole; only its `-c` object agrees with clang.

## 9. INCONSISTENCY (object file, -fPIC): thread-locals use the initial-exec model under -fPIC; a shared library built from the object can't be dlopen'ed once its TLS doesn't fit the static surplus

Repro: `findings/abi/pic-tls-initial-exec.c` + `pic-tls-initial-exec.sh`

```c
/* library, -fPIC */ _Thread_local char big[1 << 20]; _Thread_local int counter = 5;
                     int bump(int k) { big[k] += k; counter += big[k]; return counter; }
/* program */        h = dlopen(argv[1], RTLD_NOW); ... bump(3), bump(4)
```

```
$ findings/abi/pic-tls-initial-exec.sh
t: dlopen failed: libt.so: cannot allocate memory in static TLS block   relocs:  4 R_X86_64_GOTTPOFF   STATIC_TLS
n: 8 12   relocs:  2 R_X86_64_TLSGD
c: 8 12   relocs:  4 R_X86_64_TLSGD
```

With `-fPIC` clang and the full pipeline use the general-dynamic (and local-dynamic) TLS models
(`R_X86_64_TLSGD`/`TLSLD`, `__tls_get_addr`); the tape object has only `R_X86_64_GOTTPOFF`, so the linker marks the
library `DF_STATIC_TLS` and glibc's dlopen refuses it when the TLS block is larger than the static surplus (it works
for small blocks and for libraries loaded at start-up: `abi/tls/run.sh` runs threads over tape/clang mixes, all
equal). docs/tape-path.md:343 says thread-locals are "reached by the initial-exec sequence" without limiting it to
non-PIC units; the unit is still kept under `-fPIC`. Same with `-fpic`; extern thread-locals too.

## 10. INCONSISTENCY (object file): const pointer objects with address initializers are in writable `.data`, not `.data.rel.ro`

Repro: `findings/abi/const-pointer-in-data.c`

```c
int a; const int *const pa = &a; const char *const names[] = { "a", "b" }; static void f(void) { } void (*const pf)(void) = f;
const struct { int n; const char *s; } t = { 1, "x" };
int main(void) { *(const int **)&pa = 0; return 0; }     /* UB: only shows the page protection */
```

```
tape    : pa, names, pf in .data          t in .data.rel.ro      ./a.out -> exit 0
--no-tape, clang: pa, names, pf, t all in .data.rel.ro           ./a.out -> SIGSEGV (RELRO)
```

(`abi/objcmp.sh FILE` prints the symbol-table differences.) A const record with a pointer member is placed in
`.data.rel.ro` by the path, so the difference is only scalar pointer objects and arrays of pointers: `T *const p = &x`,
`const char *const s = "x"`, `int (*const pf)(void) = f`, `const void *const self = &self`, a block-scope
`static int *const p = &a`. No behaviour difference for defined programs; the objects lose RELRO protection.

## 11. INCONSISTENCY (minor, symbol table): `visibility("hidden")` on a static object or function gives a LOCAL HIDDEN symbol

Repro: `findings/abi/static-hidden-visibility.c`:
`static int st __attribute__((visibility("hidden"))); static int sf(void) __attribute__((visibility("hidden")));`
`readelf -sW`: tape `st LOCAL HIDDEN`, `sf LOCAL HIDDEN`; clang and --no-tape `LOCAL DEFAULT` (visibility doesn't
apply to internal linkage). Links and runs the same; recorded only as an object-file difference.

## 12. MISCOMPILE (ABI): a 16-byte record whose first eightbyte is only unnamed bit-field padding is passed in memory

Repro: `findings/abi/padding-first-eightbyte.c`

```c
struct A { long : 64; double d; }; struct E { long : 64; long l; }; struct G { int : 32; int : 32; double d; }; struct O { char : 8; double d; };
struct B { double d; long : 64; };   /* padding second: right everywhere */
long fa(struct A s, long x, double y); ... struct E re(long x); struct A ra(long x);
```

```
$ findings/abi/interop.sh findings/abi/padding-first-eightbyte.c
caller=t callee=t: 1004 1011 1016 1044 1006 4 1.5 [rc=0]
caller=t callee=n: 1001 140723031681897 1003 1005 1006 0 1.5 [rc=0]
caller=t callee=c: 1001 140733775197129 281467550395257 3003 1006 8 1.5 [rc=0]
caller=n callee=t: 1003 2012 1015 1043 1006 0 1.5 [rc=0]
caller=n callee=n: 1004 1011 1016 1044 1006 4 1.5 [rc=0]
caller=n callee=c: 1004 1011 1016 1044 1006 4 1.5 [rc=0]
caller=c callee=t: 1003 2012 1015 1043 1006 0 1.5 [rc=0]
caller=c callee=n: 1004 1011 1016 1044 1006 4 1.5 [rc=0]
caller=c callee=c: 1004 1011 1016 1044 1006 4 1.5 [rc=0]
```

Expected `1004 1011 1016 1044 1006 4 1.5`. clang ignores unnamed bit-fields when it classes a record, so the first
eightbyte has NO_CLASS and only the second travels: `fa`'s `s.d` in `%xmm0` (`x` in `%rdi`, `y` in `%xmm1`), `fe`'s
`s.l` in `%rdi` (`x` in `%rsi`), `re`'s result in `%rax`. The tape `fa` reads `s.d` at `0x18(%rbp)` (the stack), `x`
from `%rdi` and `y` from `%xmm0`; the tape `re` returns `%rax` = 0, `%rdx` = x. (gcc 13 agrees with clang for `A`, `G`
and `O` - the SSE data in `%xmm0` - and passes `E` as two INTEGER eightbytes, so for A/G/O the tape path matches
neither compiler.)
Boundary: the padding must cover the whole first eightbyte's members (`long : 64`, `int : 32; int : 32`, or a
`char : 8` before a double: the rest is alignment padding). A record whose *second* eightbyte is padding
(`struct B`), one with a named member in the first eightbyte (`struct { char c; int : 24; float f; }`) and a
zero-width field are right. Suspected cause: the record's class word has no class for quarters 0-1
(`tape_cc_abi_merge` is only called for named members, `c_tape_types.c:6985`), and a record whose first eightbyte has
none is taken as memory's / given a register anyway on return.

## 13. INCONSISTENCY (symbol binding; a link clang refuses succeeds): a weak redeclaration after a tentative definition makes the symbol WEAK

Repro: `findings/abi/weak-after-tentative.c`, `findings/abi/weak-after-tentative.sh`

```c
int a;
__attribute__((weak)) extern int a;
int main(void) { printf("%d\n", a); return 0; }     // other object: int a = 7;
```

```
$ findings/abi/weak-after-tentative.sh
tape bails=[]
t: OBJECT WEAK DEFAULT a
n: OBJECT GLOBAL DEFAULT a
c: OBJECT GLOBAL DEFAULT a
t + other: links, prints 7
n + other: multiple definition of `a'; .../n.o:(.bss+0x0): first defined here
c + other: multiple definition of `a'; .../c.o:(.bss+0x0): first defined here
```

clang (-O0 and -O2, silent under -Wall -Wextra) and --no-tape keep `a` GLOBAL: the attribute comes on a
non-defining redeclaration after the (tentative) definition. The tape path keeps the unit and emits WEAK, so a
second strong definition elsewhere replaces it silently where clang's object gives a duplicate-symbol link error.
(gcc emits WEAK here, and for every form below, so this is clang's rule, which the full pipeline follows.)
Boundary: the same with `extern int a; int a; __attribute__((weak)) extern int a;`, with the attribute after the
declarator, and with `weak, visibility("hidden")` (HIDDEN applies in all three, WEAK only on the tape path).
After an initialized definition (`int b = 1; __attribute__((weak)) extern int b;`) or a function's body the path
leaves ("an attribute declared after its symbol's definition (-Wignored-attributes)"); a weak attribute on a second
tentative definition (`int c; __attribute__((weak)) int c;`) and `#pragma weak` after the definition are WEAK
everywhere. Cause: the guard at `c_tape_cc.c:4433-4438` tests `BUSTER_TAPE_SYM_DEFINED`, which a tentative
definition hasn't got yet, so the redeclaration's `weak` is applied. `docs/commands/tape.md:1422` ("an attribute on a
declaration after its symbol's definition") documents the leave for definitions only.
