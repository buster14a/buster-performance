# CPU L0 contract

This is the experimental subset for [#6432](https://github.com/buster14a/buster/issues/6432).
The language design at buster `e03e5b4b8` governs anything left open.
The first workload uses the integer, record and slice part. Tests also exercise
floating arithmetic. Features outside an experiment's implemented set must be
reported separately. An unsupported input is not a successful compilation.

## Text and representation

A file is a byte sequence. Spaces, tabs and CR are blanks. LF ends a line.
Only printable ASCII and these four whitespace bytes are legal outside
strings and comments. At column zero or after a blank, two slashes start
a comment through the end of the line even inside quotes. Write a slash
after such a blank as `\/` to prevent this. Quotes must balance on each
line. A character is one byte or one escape between apostrophes, including
`'''` for apostrophe. A raw double quote in a character is invalid. The
escapes are `\q \n \t \r \0 \\ \/ \xHH \u{H…}` for quote, LF, tab, CR,
NUL, backslash, slash, a byte or a Unicode scalar (1–6 hex digits).
A name matches `[A-Za-z_][A-Za-z_0-9]*` with at most 63 bytes. Keywords
and built-in types are reserved. Numbers start with a digit. Use decimal
digits, or 0x, 0o or 0b and digits in that base. A decimal fraction has
digits on both sides of the dot. An optional decimal exponent starts with
e or E, then optional + or - and digits. Single underscores may separate
digits. An integer magnitude must fit u64. No suffixes.

Use longest-match punctuation. A keyword, name, literal, delimiter or
operator (including `..`, `=>`, `<<=`, etc.) costs one token. A semicolon
ends a statement and at most one occurs per line outside quotes and
comments. A statement may span lines. In a function body a header ends
at its opening brace. Its statements count separately. A closing brace
occupies its own lane. In a data initializer count each element separately
and replace each nested braced list with one token for its parent's limit.
Refuse at token 65. Pack consecutive complete statements greedily into
64 lanes, starting afresh in each function. Exclude the outer function
braces and signature from body counts.

The kind byte selects one of three independent dictionaries per function.
Count distinct spellings in that function, including parameters, locals,
referenced types, global constants and callees, excluding keywords,
built-ins and its own definition name. Names following a dot go in the
field dictionary. Numbers, characters and strings go in the literal
dictionary. Each permits indices 0 through 255. Refuse on the 257th entry
of any one dictionary, even if another dictionary is empty.

## Syntax

Square brackets here denote optional syntax unless quoted. A list is
comma-separated, with no trailing comma except in data and type bodies.
Each file in the corpus is a closed module. Declarations in examples below
are patterns, with spaces separating grammar symbols.

```text
file   = { declaration }
declaration = "type" id "=" ("struct" "{" { id ":" type "," } "}"
            | "enum" [int] "{" { id "," } "}" | "distinct" int ";")
            | "data" id ":" type "=" constant ";"
            | "code" id [ "[" ("pure" | "export") "]" ] ":" "fn"
              "(" [parameters] ")" [type | "(" type "," type ")"] (block | ";")
parameters = id ":" ["mut"] type { "," id ":" ["mut"] type }
type   = int | "f32" | "f64" | "bool" | id | "[" (number | ".." "u32") "]" type
       | "vector" "[" number "]" int | "mask" "[" number "]"
int    = "u8" | "u16" | "u32" | "u64" | "s8" | "s16" | "s32" | "s64"
block  = "{" { statement } "}"
statement = "data" id ["," id] [":" type] "=" (expr | "zero" | "undefined" | initializer) ";"
       | place assign expr ";" | call ";" | "return" [expr ["," expr]] ";"
       | "if" "(" expr ")" block ["else" (block | if-statement)]
       | "loop" "(" expr ")" block | ("continue" | "break") ";"
       | "for" "(" "data" id "=" expr ".." expr ["by" expr] ")" block
       | "foreach" "(" id "in" expr ".." expr ")" block
       | "when" "(" "cpu" "." "avx512" ")" block ["else" block]
       | "switch" "(" expr ")" "{" { (constant {"," constant} | "else") "=>" block [","] } "}"
initializer = "{" { (expr | initializer) "," } "}"
assign = "=" | "+=" | "-=" | "*=" | "/=" | "%=" | "&=" | "|=" | "^=" | "<<=" | ">>="
expr   = comparison { "and" comparison } | comparison { "or" comparison }
comparison = sum [ ("==" | "!=" | "<" | "<=" | ">" | ">=") sum ]
sum    = product { ("+" | "-" | "|" | "^") product }
product = unary { ("*" | "/" | "%" | "<<" | ">>" | "&") unary }
unary  = ("-" | "~" | "!") unary | primary
primary = place | literal | "(" expr ")" | type "(" expr ")" | call
        | "if" "(" expr ")" expr "else" expr
place  = id { "." id | "[" expr "]" }
call   = (id | "@" id ["." id]) "(" [ ["mut"] expr { "," ["mut"] expr } ] ")"
```

A conditional expression extends to the end of its alternative. Parenthesize it
as an operand. Binary groups associate left. Comparisons do not chain.
A literal is a number, character, string, true or false. A constant is a
literal, an enum member or an immutable module name. An enum defaults to
the smallest unsigned base holding its successive values starting at zero.
Distinct types and enums require explicit conversion. The range is half-open
with positive step (default one). Switch has no fallthrough and needs an
else or all members. A function takes at most eight arguments. No recursion,
indirect calls, variadic calls, user-defined operators or stored pointers.

## Values and checks

* A local has a value and one type throughout the function. Its initializer
  fixes that type if omitted. No shadowing. A use requires a binding in scope.
  An untyped integer adapts to a typed peer or destination, otherwise to s32
  (u32 for ranges). A floating literal defaults to f32. No implicit conversions
  between nonliteral operands. A condition is bool. Both alternatives agree
  in type. A comparison returns bool. Only the chosen alternative executes,
  and only `and` and `or` short circuit. Evaluate ordinary operands left to
  right, the RHS before the destination. At most one assignment and one
  mutating call per statement. A call's writable storage cannot occur again
  in that statement.
* Arithmetic on an integer type keeps its low width bits after **each**
  operation. Signed values use two's complement. Integer conversion sign
  extends a signed source before truncation. Converting to bool tests nonzero.
  Integer division truncates toward zero, remainder has the dividend's sign.
  Minimum divided by −1 returns minimum with remainder zero. A zero divisor
  traps. Interpret shift counts as unsigned bits of the operand width. At
  or beyond the width, the result is zero except that arithmetic right shift
  replicates the sign bit. Floats use IEEE binary32/64, round to nearest even
  at every operation, no contraction. No floating bitwise, remainder or shift
  operators. Boolean bitwise operators evaluate both operands.
* Record fields must belong to their base type. Indices are u32, checked
  before access, with failure at the opening bracket. Slices contain a
  pointer and a count. Only parameters and locals may contain slices. A
  written argument is exclusive. Borrowing the same storage through another
  alias, or using a slice after resetting its arena, is invalid. Omitted
  `mut` may be inferred in fast mode. File, clock and foreign effects require
  an explicit mutable capability. A pure external declaration promises no
  such effects. The corpus uses deterministic arguments-only stand-ins for
  imports. Such a translation counts as structural.
* Foreach iterations own disjoint indices or ordered claims. Skipped claims
  contribute zero. A claim starts at the counter plus the exclusive sum of
  earlier counts, with unsigned overflow and bounds checked. Empty ranges
  are valid. One claim per counter per iteration, outside inner loops.
  Parallel execution counts, scans and then writes. Reductions combine
  partials, last values select the greatest setting index. A failure stops
  the program, with no promise about writes by concurrent iterations.
  Missing vector lanes access nothing and cannot fail. `when` selects a
  target branch before emission.

## Differential contract

For translated functions compare the return bits and mutated inputs, or
the first failing check and its ordinal in the body. A separate bounded
test build stops on exhaustion of loop fuel. Count these cases separately
from both successful execution and traps. No fuel or observation machinery
belongs in timed builds. Compare original C execution only on an identified
domain of defined, meaning-preserving inputs. Keep the practical
faster-of-two C comparison and the checked pair separate.

A compile starts in a fresh process with source files, producing ELF64
x86-64 relocatable objects with a defined function symbol and unwind entry
per retained function, and relocations for external references. All three
Buster arms must emit identical bytes. Compare function sets and unwind
coverage across languages. Never count source-to-IR alone as compilation
to object. All quantities for the gates refer to the full retained set.

## Step 2 executable profile

The corpus and arithmetic suite use the following closed part of the
grammar. This is the scope of the initial interpreter and the C printer.

* One file contains pure imported function signatures, earlier typed
  integer functions, flat struct declarations with number fields and
  function definitions. Parameters are numbers, bools, records or slices
  of numbers or records. A record argument is a reference. A slice is an
  address followed by a u64 length. Storage uses the natural size and
  alignment of each number. Struct fields stay in order, and struct size
  rounds up to maximum field alignment. Bool uses one byte, 0 or 1.
* The generated sources use decimal magnitudes, true and false, single
  local declarations, `zero` with an explicit type, single results or void,
  assignments including compound updates, direct calls, if/else, loops,
  switch with literal cases, break and continue. Test code observes exact
  return bits, plus a checksum of the final
  writable and input bytes on success. A zero divisor identifies the
  operator, an invalid index identifies the opening bracket. In the test
  transcript the location is one plus the token offset from the first
  body token. On failure there is no memory comparison. Shared loop fuel
  allows 2,048 entered iterations and reports 4294967295 on exhaustion.
* The `bits_` imports count leading or trailing zeros (width for zero),
  count set bits or retain the low n bits. Other structural imports
  (`ext` followed by arity and a name) take and return u32. Their test
  implementations in the C driver and interpreter depend only on the name
  and arguments. These implementations do not enter any compiler input.
* Range syntax, foreach, vectors, target selection, aggregate declarations
  beyond those above, multi-result procedures and effect inference require
  separate tests. The arithmetic and differential counts here say nothing
  about their implementation. Lexical coverage beyond the generated text
  is checked separately in the text stage.
