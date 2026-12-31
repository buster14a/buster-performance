You read three test tools of a C compiler and say which of 99 known faults they could have found. Reading only: change nothing, run nothing.

The tools, in this repository:

1. `src/tests/compiler/gen.c` (`wf_gen`): random programs in three modes, `init` (one object and its initializer; compares the object's bytes with clang's and gcc's), `expr` and `wide` (one expression; compares its value and the variables it assigns). Programs are written as text by functions that call gen_string, gen_put and similar. What it can draw is what these functions can write.
2. `src/tests/compiler/calls.c` (`wf_calls`): a random signature, one caller and one callee, each compiled by four compilers, linked in all pairings and run.
3. `src/tests/compiler/tokfuzz.c` (`wf_tokfuzz`): takes the C files of `src/samples/compiler/values`, changes one or two tokens outside preprocessor directives, and compiles the result with two drivers, `buster-cc` and `buster-opt -O2`. It reports only if one driver refuses and the other doesn't, if their messages differ, or if one crashes or runs out of time (10 seconds). It doesn't run the program and doesn't compare with clang.

For each fault below, answer two questions about each tool:

- **Drawn?** Can the tool write a program that has the fault? For `wf_gen` and `wf_calls`, name the function and line that writes the construct. If no function writes it, the answer is no. Don't answer "in principle": look for the text. For `wf_tokfuzz`, yes only if changing one or two tokens of an ordinary C file (declarations, expressions, statements, no directives, no command line options) gives it.
- **Noticed?** If it is drawn, would the tool's own check see the fault? For example, a store that touches a neighbouring byte isn't seen by a comparison of values.

Give one table with a line for every ID, in the order of the list, and nothing left out:

| ID | Tool | Drawn | Where (function:line) | Noticed | Why, in a few words |

Use `none` as the tool where no tool draws it. If several tools draw it, give the best one. Then list the answers that you are unsure about, at most fifteen, with the reason.

Work economically: read the three files (skip process handling, shrinking and main), then answer. At most 25 requests. A guess marked as a guess is better than no answer.

The faults (the drivers that have it in brackets: cc is `buster-cc`, O2 is `buster-opt -O2`):

- D-0001 [O2 cc]: break and continue inside a statement expression are refused
- D-0003 [O2 cc]: a store to a bit-field rewrites the members beside it, which another thread may store to
- D-0004 [O2]: __builtin_floor/ceil of an integer or long double give wrong values, and __builtin_ctz of a complex object crashes
- D-0005 [cc]: returning a 3-byte structure from a pointer loads 8 bytes and faults at a protected page end
- D-0006 [O2]: __atomic_compare_exchange_n writes *expected after a success
- D-0007 [cc]: if on a 52-bit bit-field tests only its low 32 bits
- D-0008 [cc]: a pointer passed for a transparent union parameter is not dereferenced
- D-0009 [cc]: a float literal is rounded twice through double
- D-0010 [cc]: a folded 0.0 / 0.0 initializer is the positive quiet NaN
- D-0011 [cc]: an unsigned bit-field narrower than int divides as unsigned when its value goes through the frame
- D-0012 [O2 cc]: tokens after a compound literal in a _Generic arm are kept
- D-0013 [O2]: GNU case-range bounds are converted to the switch type before the range is compared
- D-0014 [O2 cc]: two empty case ranges are refused as duplicate case values
- D-0015 [O2]: a block-scope struct T; declaration is ignored, so a later struct t pointer uses the outer layout
- D-0016 [cc]: unary plus and ?: of a narrow unsigned bit-field are not promoted to int in an unevaluated operand
- D-0017 [cc]: a missing -include header is silently ignored instead of diagnosed
- D-0023 [O2]: _Atomic of a function pointer type in a function is treated as an int
- D-0024 [O2 cc]: an extern object that is only declared becomes an undefined symbol
- D-0025 [O2 cc]: a call in a constant-false if branch leaves no undefined symbol
- D-0026 [O2 cc]: a local declaration reached again zeroes its object before evaluating its initializer
- D-0027 [cc]: in a batch, stringizing a header's 64-bit integer constants loses their source spelling
- D-0029 [O2 cc]: a directive whose name is no identifier compiles without a message
- D-0030 [O2 cc]: sizeof of a keywordless builtin call is refused as an unknown builtin
- D-0031 [O2 cc]: a comma or assignment between ? and : ends an initializer element, argument or sizeof operand
- D-0032 [O2 cc]: block-scope extern declarations under #pragma GCC visibility push(hidden) get default visibility
- D-0033 [cc]: an empty initializer for a scalar inside a static aggregate is refused
- D-0034 [O2]: in a unit with 20,000 functions some silently get -O0's code, since the optimizer's tables are estimated too small
- D-0037 [O2 cc]: a macro call that an unbalanced ( in an argument lets end behind the expansion is refused (the report's form with #; its first form compiles at the report's own revision)
- D-0038 [cc]: a macro named __has_feature is ignored in #if in favor of the built-in query
- D-0039 [O2 cc]: __extension__ with nothing behind it is accepted in a struct member declaration
- D-0040 [O2 cc]: a function named only where its value is not needed stays an undefined symbol
- D-0042 [O2 cc]: an if with a 128-bit constant zero condition keeps a reference to code that can never run
- D-0043 [O2 cc]: an unused static object stays in the object and requires a function its initializer names
- D-0044 [O2 cc]: a declarator after an initializer spanning tiles is refused (from 24,818 numbers on at these revisions; the report has 24,817)
- D-0045 [cc]: an old-style function returning a function pointer survives a tile cut at its parameter declaration
- D-0046 [cc]: compiling a source read from a named FIFO stops after the first short fragment and drops later definitions
- D-0047 [O2 cc]: under -std=c17 trigraphs are not replaced, so sizeof("??=") is 4 instead of 2
- D-0048 [O2 cc]: in a run over two files, the second, a symbolic link to the first one's object, loses its source
- D-0049 [O2 cc]: as 6541a, but the lost source is exactly as long as the object that replaces it (the case that docs/commands/wavefront.md leaves open)
- D-0052 [O2 cc]: __builtin_complex is accepted in a static initializer
- D-0053 [O2 cc]: a long double _Complex return value survives cleanup calls that make nested calls
- D-0054 [O2 cc]: a directory given as both -I and -isystem keeps its later include position
- D-0055 [O2 cc]: a -D definition longer than 1,023 bytes silently loses its end and gives wrong code
- D-0056 [O2 cc]: an enum constant declared in an if condition stays visible after the if
- D-0057 [O2 cc]: a prototype-scope enum does not change the outer array bound
- D-0058 [O2]: pointer __atomic_fetch_add is rejected by the optimizer verifier
- D-0059 [O1 O2 Os]: converting 1.0 to unsigned long sets FE_INEXACT under FENV_ACCESS ON
- D-0060 [O2 cc]: unrequested deferred helpers after 17 or 33 used inline functions are not emitted or referenced
- D-0061 [O2]: a discarded floating division still raises FE_INEXACT when FENV_ACCESS is on
- D-0062 [O2 cc]: an initializer replacing a tentative TLS declaration leaves the old .tbss size allocated
- D-0063 [O2 cc]: a zero-initialized global array above 16 MiB is refused instead of placed in .bss
- D-0064 [O2 cc]: a table repeating one macro string literal 8,193 times exhausts the string buffer instead of reusing it
- D-0065 [O2 cc]: one-byte thread-local globals are padded to 16 bytes and overflow .tdata at 16385 bytes
- D-0069 [O2 cc]: a malformed #define with a # operator before a non-parameter is accepted without a message
- D-0070 [O2 cc]: a declaration with no type specifier compiles without a message
- D-0071 [O2 cc]: aligned(64) on a parameter is silently ignored instead of honored or refused
- D-0075 [cc]: a macro argument with unmatched parentheses is substituted even where an inner macro drops it
- D-0076 [cc]: a macro's hide set wrongly suppresses a call formed by rescanning its own expansion
- D-0077 [O2 cc]: a comma in the middle operand of ?: in #if selects the wrong branch
- D-0083 [cc]: a constant large flexible-array offsetof keeps its 64-bit value in a function
- D-0084 [cc]: a carriage return without a line feed does not end a // comment
- D-0085 [O2 cc]: an asm label naming another declared function leaves two global symbols of that name
- D-0086 [O2 cc]: a struct object initializes an object of a different struct type without a message
- D-0088 [cc]: calls in the memory-order arguments of atomic builtins are dropped
- D-0089 [cc]: same-width atomic operations do not convert a float operand to the atomic object's integer type
- D-0090 [O2 cc]: a 16-byte __atomic_store_n writes only 8 bytes
- D-0092 [O2 cc]: a packed enum has the smallest type that holds its enumerators
- D-0093 [O2 cc]: a parameter cannot be used in a later parameter's size expression
- D-0094 [O2 cc]: casts to a union in static initializers are refused
- D-0095 [cc]: an empty include directory is skipped when resolving <../x.h>, taking a later directory's header
- D-0096 [cc]: while (1) return 7; as a function's last statement loops for ever
- D-0097 [O2 cc]: an open array with an empty initializer has size 0 but is refused or given one element
- D-0098 [O2 cc]: a comma in the middle operand of ?: ends an array initializer element
- D-0099 [O2 cc]: a string literal behind __extension__ or _Generic initializes a char array (__builtin_choose_expr was refused for another reason before)
- D-0100 [O2 cc]: commas in parentheses count as elements of an array literal without a size
- D-0101 [cc]: a block-scope redeclaration of a function with a list of names has no message (C17 6.7.6.3p3)
- D-0102 [O2]: a malformed prototype at file scope that a later definition replaces has no message
- D-0104 [O2 cc]: extra tokens after the macro name in #ifdef are accepted without a message (without -std=c17, where both drivers have the message since 28 December)
- D-0105 [O2 cc]: using a statement expression with no value as an int compiles without a message
- D-0106 [O2 cc]: target("avx2") and target("avx512f") functions return wide vectors through a hidden pointer at baseline
- D-0107 [O2 cc]: a NaN with < or >= does not raise FE_INVALID
- D-0108 [O2 cc]: stringizing a retained GNU variadic comma keeps the space after it
- D-0109 [O2 cc]: a labelled pragma pack pop that skips another frame restores the wrong packing and mislays out a struct
- D-0110 [O2 cc]: C17 pedantic mode accepts an omitted variadic argument and a GNU named variadic macro without a message
- D-0111 [O2 cc]: compiling two units in one run replays a header with another unit's macro state
- D-0112 [O2 cc]: an unsized automatic array with an anonymous member struct initializer gets too many elements
- D-0113 [O2 cc]: a unbraced union initializer starts with unnamed bit-fields does not swallow later members
- D-0114 [O2]: a braced _Complex member initializer keeps both its real and imaginary values
- D-0115 [O2 cc]: a range designator followed by another struct initializer loses earlier elements and copies the wrong one
- D-0119 [O2 cc]: a packed struct with an unaligned float _Complex member is taken from registers, not from memory
- D-0120 [O2 cc]: a struct of four bytes at 33 levels of nesting is passed in memory instead of a register
- D-0121 [O2 cc]: a unit with more than 65,536 floating constants is refused
- D-0122 [cc]: nested operands in unchecked sizeof take exponential time instead of linear time
- D-0123 [cc]: a chain of 12,000 -> compiles or is refused without crashing the compiler
- D-0125 [cc]: comma-paste __VA_ARGS__ expands macros inside its argument before rescanning
- D-0126 [O2 cc]: a struct defined in __typeof__(sizeof(...)) is usable behind the declaration
- D-0128 [O2 cc]: a static pointer that gets a string literal through a const pointer compares unequal to it
- D-0130 [cc]: goto past an array of pointers to a VLA compiles without a diagnostic
- D-0131 [O2 cc]: pause, fence, cache-line and MXCSR intrinsics become undefined external calls
