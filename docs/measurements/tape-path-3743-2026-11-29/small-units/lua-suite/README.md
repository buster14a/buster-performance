# Lua's own test suite on the interpreter `--tape` builds, and the wrong code it found (buster#3743, 2026-11-30)

The comparison's five Lua scripts were the only run check of the interpreter the tape path builds. This directory
has Lua 5.4.8's own test suite run on it in both of its modes, the wrong code its complete mode found in a statement
expression's `if` and `do` (on `main` since buster#3800), the fix, and what checks the fix.

The suite is `lua-5.4.8-tests.tar.gz` from lua.org (sha256
`9581d5a7c39ffbf29b8ccde2709083c380f7bbddbd968dcb15712d2f2e33f4e5`), 27 files run by `all.lua`; it is not in either
repository. Everything here but the `sqlite3.c` counts ran in the session's container, so nothing here is a timing.
The product is `main` at `c4b00fb24` (with buster#3811) and the same with `scripts/stmt-expr-spill-1.patch`,
which is buster#3821.

## The two modes

| | clang `-O1` | `--tape`, `main` | `--tape`, fixed |
| --- | --- | --- | --- |
| portable (`lua -e "_U=true" all.lua`; Lua as released, 33 objects) | `final OK !!!` | `final OK !!!` | `final OK !!!` |
| complete (Lua with `ltests.c`, `LUA_USER_H="ltests.h"` and readline: 34 objects; the suite's 5 C libraries) | `final OK !!!` | **SIGSEGV in `init_registry`, before the first line** | `final OK !!!` |

- `scripts/luaport.sh NAME LUA` runs the portable mode in a copy of the suite; `results/portable/clang.out` and
  `tape.out` are the two outputs, 310 lines each, the same once numbers are taken out (random seeds, memory totals,
  the clock).
- `scripts/luafull.sh NAME COMPILER...` builds Lua for the complete mode, each unit by `COMPILER... -c` and linked
  by clang, builds `libs/` the same way, says which path wrote each object, and runs `all.lua`.
  `results/complete/clang.out` and `tape.out` are the outputs (506 lines each): the same but for the interpreter's
  own path and three lines of dots that `constructs.lua` prints along a random walk. All 34 objects and the 5
  libraries are the tape path's (`buster tape` in `.comment`).
- The complete mode turns on every `lua_assert` (`ltests.h` defines `LUAI_ASSERT`), the suite's allocator that
  checks every block, and the VM without its jump table. `main.lua` expects readline's echo of a prompt, so the
  interpreter is built as the makefile's `linux-readline` (`-DLUA_USE_READLINE`, `-lreadline`); without it
  `main.lua:385` fails for clang's build too. `files.lua:84` expects a seek on standard input to fail: the scripts
  give the run a pipe (the tool's standard input was `/dev/null` in some calls, which takes a seek).

## The crash

`results/complete/tape-main-crash.txt` (gdb) and `init_registry-main.txt` (the object's code). `lstate.c`:

```c
sethvalue(L, &g->l_registry, registry);     /* val_(io).gc = obj2gco(x_); ... */
```

With `lua_assert` on, `obj2gco(x_)` is `(assert(x_->tt >= LUA_TSTRING), &(cast_u(x_)->gc))`, and glibc's `assert` in
GNU's modes is a statement expression: `({ if (expr) ; else __assert_fail(...); })`. What `main` made of the store:

```
6c4:  mov  -0x20(%rbp),%rax     ; io: the store's address, waiting in rax
6c8:  mov  -0x28(%rbp),%r10
6cc:  cmpb $0x4,0x8(%r10)       ; the assertion
6d1:  jb   6dc
6d7:  jmp  6ff                  ; it holds: around the else
6dc:  mov  %rax,-0x30(%rbp)     ; the call's spill of io, in the else alone
      ...
6fa:  call __assert_fail
6ff:  mov  -0x28(%rbp),%rax
703:  mov  -0x30(%rbp),%r10     ; io read back from its slot on both paths
707:  mov  %rax,(%r10)          ; the crash
```

At a statement expression's `if` or `do` the path called `tape_cc_spill_before_branch`, the routine `&&`, `||` and
`?:` call before code that runs on one path. It spills the values under the top one and leaves the top, because
there the top is the operator's condition. In a statement expression the top is the last value the expression
around made: the store's address here. It stayed in its register, and the call in one arm spilled it on that arm
alone.

A `do` has a second form: the spill is made in the body, and runs again each time around with what the register
holds by then. That one was in the RAD Debugger's units. `results/rad/` (`radunits.txt`, `fndiff.txt`, the function's code
before and after): of the five units' 12,630 symbols the fix changes one function, `lnx_dmn_process_alloc`
(`linux_demon.c`, which `raddbg` and `raddbg_server` have), and one instruction of it:

```c
process->fd = LNX_RETRY_ON_EINTR(open((char *)str8f(scratch.arena, "/proc/%d/mem", pid).str, O_RDWR));
```

`main`'s jump back to the loop's top lands on the spill of `process` (`je +0x69`); when `open` is interrupted once,
the second pass stores what `rax` holds then, `errno`'s address, and the descriptor is written through it. With the
fix the spill is before the loop and the jump lands after it (`je +0x6d`); the size is the same.

## The fix

`scripts/stmt-expr-spill-1.patch`: in `tape_cc_stmt_expr_statements` (`c_tape_cc.c`), at `if` and `do`,
`tape_cc_spill_all(cc, cc->values + 1, cc->vtop)` in place of `tape_cc_spill_before_branch(cc)`: every value of the
expression around leaves its registers before the branch, by the routine a call uses.

## What checks it

- **516 shapes against clang** (`scripts/segen.py`, `se_main.c`, `seeach.sh`, `serun.sh`; `results/shapes/`).
  43 things an expression holds when a statement expression starts (a product before a `+`, a store's address with
  and without an index, a compound assignment's, a member's, a `double`, a `float`, a call's earlier arguments, its
  callee, a conditional's value, an array's index, a compare, a switch's and an if's condition, a `long double`, a
  record's value from a call) times 12 bodies (a call in an `if`'s arm, in its else, in both, in a `do` run once and
  twice, in an `if` in a `do`, in a nested `if`, an assignment from a call, glibc's `assert` as it expands, an arm
  that needs more registers than there are). Each function runs over 13 inputs in a process of its own; clang's
  6,708 lines are the same at `-O0`, at `-O2` and under its undefined-behaviour sanitizer (`clang.out`).
  **On `main` 305 of the 516 functions differ or crash** (`main.txt`, `differ-on-main.txt`): 30 of the 43 contexts,
  every body. With the fix none does (`fixed.txt`).
- **`test-tape`'s program** (`programs/s1.c`, with `main1.c` to run it alone): ten of the shapes, each `if`'s
  called twice from one frame, with the arm's call made and then without it, so that a spill made in the arm leaves
  the first call's value in the slot: a wrong number, not a wild store. `run(6)` is 5397886085065105135 by clang at
  `-O0`, at `-O2` and under its sanitizers, and by the path; `main`'s path gives 9205565029241663237.
- **Planted faults** (`scripts/fault2.py scripts/faults8.py`, `results/faults8.log`): eight in the fix's line (the
  old call back; the top left out; only the top; `if` alone; `do` alone; the lowest value left out; the `do`'s top
  taken before the spill; no spill). Each fails the program, with six different wrong results.
- **Objects.** The corpus's 5,162 units in two modes: the 2,810 objects the path writes are the same bytes with and
  without the fix. So are musl's 1,355, Lua's 33 (as released), `sqlite3.c`'s and its shell's. The `libc.a` of the
  path's objects runs the comparison's workload to its checksum (977155734192), Lua its five scripts with clang's
  output, SQLite's shell the repository's four scripts.
- **SQLite with its assertions on** (`scripts/sqdebug.sh` with `EXTRA=-DSQLITE_DEBUG`, `results/sqlite-debug.txt`).
  `SQLITE_DEBUG` makes `ALWAYS(X)` `((X)?1:(assert(0),0))` and `NEVER(X)` its mirror: an `assert` in a conditional's
  arm. Both units are the tape path's either way. The shell `main`'s path builds crashes in three of the
  repository's four SQL scripts; with the fix all four print what clang's `-O0` build of the same prints. One
  function of `sqlite3.c` changes, `updateAccumulator`.
- **The checker's programs** through the path against clang (`../long-double/scripts/xcheck`): 154 objects by the
  harness and 77 units by the product agree, with the two known lines.
- `test-tape`: 73 programs and 59 refusals, under the address and undefined-behaviour sanitizers and under the
  memory sanitizer too; the unit's call graph has no cycle (563 functions); the static analyzer has no finding on
  either tape unit.

## `sqlite3.c` on the 9700X

`scripts/chain-se1.sh`, under the lock; `results/prod-c4b00fb24.log` and `prod-stmt-expr-spill-1.log` (30 runs
twice):

| | instructions | user cycles | elapsed |
| --- | ---: | ---: | ---: |
| `main` at `c4b00fb24`, `--tape` | 157,629,354 and 157,629,363 | 63.50 M and 63.50 M | 12.55 ms |
| with the fix | 157,629,314 and 157,629,316 | 63.48 M and 63.41 M | 12.55 and 12.54 ms |

The same count to 50 instructions: the changed code is not on `sqlite3.c`'s path.
