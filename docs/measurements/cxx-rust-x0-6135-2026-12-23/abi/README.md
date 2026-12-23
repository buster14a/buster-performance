# X0.4: can the engine write C++ objects?

**Yes. Nothing looks infeasible, and no new micro-op code is needed.** Hand-written micro-ops through the engine's
unchanged encoder, with a throwaway object writer (`object.h`), give objects that work with clang++'s and g++'s.

| Check | Result |
| --- | --- |
| Exceptions, sharing, classes and calls: 49 checks and a `noexcept` case, in 72 links (clang++ and g++, `-O0` and `-O2`, three kinds of program, three linkers, both link orders) | 64 links pass everything. The other 8 are `buster-ld` with the compilers' own `-fno-pie` objects ([#6147](https://github.com/buster14a/buster/issues/6147), [#5885](https://github.com/buster14a/buster/issues/5885)) |
| An object with 140,013 sections, 140,007 symbols and 70,001 groups | Links and runs with all three linkers |
| Mistakes planted in our half | 26 of 26 noticed (`faults.tsv`) |
| Class layouts worked out from the ABI's rules | All 205,985 classes of the 17 units equal clang's: sizes, alignments, primary bases and 160,613 offsets (`layouts.tsv`) |
| Mangled names read into rows and written back | All 55,381 come back unchanged, with 506,766 substitutions worked out again (`names.tsv`) |
| Closure numbers worked out from the order of the text | All 1,221 equal clang's (`lambdas.tsv`) |

## What the engine must change

| Today (buster at `33cbb67`) | Needed |
| --- | --- |
| A call is one micro-op | Nothing in the encoder. A label on each side of a call that may throw, and a side table with its landing pad and action |
| `LOAD_RIP` always reads the symbol itself | A mark on the symbol number for "through the GOT", which becomes `R_X86_64_REX_GOTPCRELX`. The personality, type information and library symbols need it in PIE programs |
| Functions start with a frame and end in `leave; ret` | Thunks without a frame that end in a jump (`JMP_REL32` with a relocation works), and functions that end in `__cxa_throw` or `_Unwind_Resume` |
| One `.text`, no groups | A section and a COMDAT group for each inline function, template instance, inline variable, guard, vtable, VTT and type information, with the function's exception table in its group |
| One unwind header | A second one with the personality (through a hidden `DW.ref.*` pointer) and a pointer to each function's exception table |
| `WfObjSym.shndx` has 16 bits, one of them a mark | A 32-bit section number, `.symtab_shndx`, and the counts in section 0 past 65,279 sections |
| `BUSTER_WF_MAX_SYMS` is 65,536 | More, for units past the largest here: `ScalarEvolution.cpp` has 20,679 symbols and 23,727 sections |
| 32,768 labels a tile | Enough as long as a tile ends before them. A call that may throw takes two, and its landing pad one |

Things to remember when the emitter is written:

- At a landing pad `rax` holds the exception and `rdx` the selector. Behind a call with arguments on the stack, `rsp` still
  counts them, so the pad resets it.
- A `noexcept` function needs a table that leaves the call out. A table entry without a landing pad lets the exception pass.
- clang++ and g++ name an inherited constructor differently: clang writes its class as a name, g++ as a type that later parts
  of the name refer back to. The design follows clang.
- A template's name is a substitution by declaration, not by spelling: overloads are spelled out again (12 of the names).

## Not covered

Thread-local variables' wrappers, constructors that run at start-up (`.init_array`), `throw(...)` lists (removed in C++17),
thunks that adjust a result through a virtual base, and shared libraries, which the plan leaves out.

## The files

| File | What it is |
| --- | --- |
| `object.h` | The object writer and one-line helpers over the engine's micro-ops |
| `cases.c`, `theirs.h`, `theirs.cpp` | Our half, what both know, and the half that clang++ and g++ compile |
| `many.c`, `many.cpp` | The object with 70,000 inline functions |
| `build.sh`, `run.sh`, `faults.sh` | Build our half, make `links.tsv`, plant the mistakes |
| `shapes.cpp`, `layout.c` | A clang plugin that lists each class's parts and clang's layout; the program that works the layout out from the parts |
| `names.c` | The name reader and writer |
| `lambdas.cpp`, `lambdas.py` | A clang plugin that lists closures; the numbers from their order |
| `objects.sh`, `objects.py`, `objects.tsv` | What clang's `-O0` objects of the units hold |

```sh
abi/build.sh ENGINE OUT                      # ENGINE: a buster tree at 33cbb67
OUT/abi-cases ours.o && OUT/abi-many many.o 70000
abi/run.sh ours.o many.o BUSTER_LD WORK > abi/links.tsv
abi/faults.sh ENGINE WORK > abi/faults.tsv
clang++ -shared -fPIC -fno-rtti -std=c++17 -I/usr/lib/llvm-23/include abi/shapes.cpp -o shapes.so    # and lambdas.cpp
X0_SHAPES=FILE clang++ FLAGS -fplugin=shapes.so -fsyntax-only UNIT && layout FILE
llvm-nm-23 UNIT.o | awk '{print $NF}' | sort -u | names
```

`buster-ld` was built from main at `3827c17`. The programs ran in a cloud container (Ubuntu 24.04, clang 23.1.8, g++ 13.3, GNU
ld 2.42, LLD 23.1.8); nothing here is a timing.
