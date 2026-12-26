# Parsing and typing 64 tokens in registers

For the algorithm question in [Buster #6435](https://github.com/buster14a/buster/issues/6435),
I would try the **nearest weaker operator** kernel first. Keep a token in its
original byte lane. Build the tree as three vectors of lane numbers. Then
turn the tree edges that require equal types into cycles. Six rounds of
byte permutations and maxima give every node the type chosen for its cycle,
even when the only typed operand is at the far end of a long expression.

This standalone experiment addresses the algorithm question ahead of
[#6434](https://github.com/buster14a/buster/issues/6434). The
[L0 tracker](https://github.com/buster14a/buster/issues/6430) records
the status of the compilers and their performance gates.

## What fits

The two kernels use the same type checker. I counted instructions in the
Clang 22 disassembly along the paths taken by 100,000 generated windows.
These are estimates for this small expression language. Neither build
spilled vector state to the stack in `window`. Build with
`-DBUSTER_NEAREST=1` for the search. The default builds the mask fold.

| Operand algorithm | Instructions per iteration | Mean iterations | Estimated instructions per input token |
| --- | ---: | ---: | ---: |
| [Nearest weaker operator](nearest.c) | 14 | 6.21 | 6.14 |
| [Fold ready operators by masks](window.c) | 49 | 4.92 | 9.35 |

The first result leaves a reason to run the full experiment. The search
uses several dependent byte permutes per round. It could still lose on
cycles. The [counts and tests](checks.md) include all input lanes through
the terminators, the outputs and the lookup of a **prepared** name table.
They omit the work of constructing those inputs, binding declarations,
settling locals and the larger language. There are no timing results here.

## Keep positions stable

Pack complete statements of one function up to 64 tokens including their end
marks. Given a mask of eligible ends in the next 64 tokens, cut at the
highest set bit. An empty mask with a full unterminated statement is a
length error. Headers, table elements and brace handling need the exact
boundary rules of [#6432](https://github.com/buster14a/buster/issues/6432).

One ZMM holds 64 kind bytes and a second holds 64 dictionary indices.
Other ZMMs hold one property per byte, including tree links. A bit mask
marks a set of positions. Keep the original token base for diagnostics.
Only the input and final outputs need a memory address per column.

In [window.c](window.c), `prepare` takes 1 to 64 tokens, validates runs of
nonempty binary expressions with grouping parentheses and end markers,
and computes the binding key. The inclusive sum of +4 for an open and
−4 for a close takes shifts by 1, 2, 4, 8, 16 and 32 bytes. Reject a negative
prefix, depth 32 or a nonzero depth at **any** end. The first underflow
or overflow sets the sign bit. A legal depth of 31 needs at least 62
brackets, one atom and one end. Validate the entire window before using
its links. Inactive tail bytes are zero.

For a binary operator use `4 * depth + binding`, where the four bindings
in increasing order are logical, comparison, additive and multiplicative.
Grouping tokens drop out of the active mask. Atoms have search key 255 and
ends have key zero. Higher keys bind tighter. For example, with `a` and
`b` both of type `u8`, the expression `1 + a * 2 < b ;` gives

| Lane | Token | Left | Right | Parent | Result type |
| ---: | --- | ---: | ---: | ---: | --- |
| 0 | 1 | | | 1 | u8 |
| 1 | + | 0 | 3 | 5 | u8 |
| 2 | a | | | 3 | u8 |
| 3 | * | 2 | 4 | 1 | u8 |
| 4 | 2 | | | 3 | u8 |
| 5 | < | 1 | 6 | 5 | bool |
| 6 | b | | | 5 | u8 |
| 7 | ; | | | | fence |

### Find all parents and both children together

`nearest` starts with each lane's previous and next active positions,
including ends. Compress the positions under the active mask and expand
under that mask with its first bit cleared to shift by one active lane.
Reverse the masks for the other direction. The last end doubles as the
left fence for the first expression.

For each node `i`, find the closest weaker node on each side, all lanes at
once. An earlier operator wins a binding tie, giving left association.

```text
skipL = key[L] >= key[i]            skipR = key[R] > key[i]
if skipL and key[L] <  key[left]   then left  = L
if skipR and key[R] <= key[right]  then right = R
L = select(skipL, L[L], L)         R = select(skipR, R[R], R)
```

Initialize the two child candidates to the immediate neighbours. Each
line is a vector operation or a few of them. Both jumps read the old links.
Stop when both skip masks are empty. Among the two weaker neighbours the
tighter one is the parent, with the left winning a tie. Two fences mean a
root, stored as its own parent.

**Why the jumps preserve children.** On the left, a jumped interval contains
only keys at least as tight as the lane we jumped from. Record that lane
before jumping. The weakest skipped key is the left child and a tie goes
to the nearer, rightmost occurrence. On the right, skipped keys are strictly
tighter and the rightmost tied candidate replaces the previous one. Thus
each side retains the root of its operand interval. The search moves
outward to a fence in the worst case. Its iteration count depends on shape.
A comparison with a comparison as its left child at the same depth is an
error. Apply the analogous check to mixed `and` and `or`.

### A second way to obtain the same links

`fold` contracts all ready runs. Look at consecutive pending operators
within a statement. A stronger predecessor blocks the entire tied run
to its right. A stronger successor blocks the last member on its left.
So `a*b+c+d` must wait at both plus signs, while `a+b+c*d` can do the
first addition and the multiplication together. For run heads H and
left-blocked heads B, the borrow in `((H ^ B) - B)` fills positions after
a blocked head until the next unblocked head. Clear the heads and OR B
back in. A zero-key end stops the borrow.

Let M mark the live atoms and operators, omitting fences. Let O mark the
ready operators. In the compact alternating sequence,

```text
r     = PEXT(O, M)
right = PDEP(r << 1, M)
left  = PDEP(((r >> 1) & ~(r << 1)) | (r & (r >> 2)), M)
```

For `a-b-c`, the right sources are `b,c` and the left sources are `a`
and the first minus. The first term picks each run's initial atom, the
second all but its last operator. Compress positions at each source mask
and expand into O. Reverse the transfers for parents. Remove both source
masks from M. Only the last result of a run survives. Two neighbouring
expressions contribute adjacent atoms at their boundary, so no pair of
operators two active positions apart can straddle it.

## Type a whole component together

The tree stays intact for emission. Build a separate successor vector for
type checking. An equality component is a set of nodes required to have
one type. Walk each in preorder and link its last node back to the first.
For the example above the cycles are `1 → 0 → 3 → 2 → 4 → 6 → 1` and
`5 → 5`. The two sides of the comparison agree with one another. The
Boolean result cannot make the arithmetic Boolean.

| Operation | Equality edges | Independent checks |
| --- | --- | --- |
| Arithmetic, bitwise, logical | Both inputs and result | Operator domain, Boolean requirement for logical operations |
| Scalar comparison | Both inputs | Boolean result, allowed operand types |
| Field, index, call, conversion | Each side and the result separate | Owner, index type, signature or conversion rule |
| Conditional | Both value arms and result | Boolean condition |

`successors` constructs all these walks without traversing each tree.
An ordinary internal node visits its left child first. On finishing a
left subtree visit its right sibling. On finishing a right subtree climb
to its parent until a sibling or the end of the component is reached.
Encode a climb as the parent lane and a stop as a self-link. Five
`up = up[up]` permutes cover 32 edges, enough for at most 31 binary
operators. Under a comparison, the two operand roots point to one another
on exit. A separate input loops back to its own root. A guard enters just
its right child. Infix position relative to the parent tells left from
right.

Assign each node a witness byte. An expected type gets priority 128, a
known type 64 and an adaptable literal or unconstrained operator zero.
For either nonzero class add `63 - lane` to choose the earliest witness.
In parallel, repeat six times with old values on the right

```text
w    = unsigned_max(w, w[next])
next = next[next]
```

Each round doubles the covered path, so every lane sees its whole cycle.
The low six bits, reversed, select the witness's type with one `VPERMB`.
A witness holds a position, leaving all 256 type byte values available.
Check **every** fixed type against the result, then operator domains and
literal fit. Keep failures as masks. For the probe only, literals are
nonnegative bytes, with `s32` as the default in a cycle with no witness.
A pending dependency is never a reason to default. The real checker must
also handle floating and range defaults, masks, enums and literal classes.

## Extending the kernel to a body

[roles.c](roles.c) exercises one preclassified example with supplied
signature and field rows. The example uses the same tree builders and
successor construction.

```text
r.f[i+1] + f(u8(n), if (ok) 1 else v);
```

Here `r.f` is an array of bytes indexed by `u32`, `i` and `v` are `u32`,
`n` is `s32`, and the callee takes `(u8, u32)` and returns `u8`.
Treat `.`, `[` and a call's `(` as infix operators with postfix binding
at the **outer** depth. Their enclosed arguments bind one depth higher.
The comma separates two argument roots. Use the condition's `)` as a
guard operator joining just its right input to its result and `else` to
join the two arms. There is no extra token. Each child looks up its
parent's left or right requirement. The index and second argument supply
`u32` context to both literals. The conversion result is a byte, while
its input keeps its own type. The test changes the owner, index, function,
type name, conversion input, condition, arm and parameter separately.

The following work still belongs in the complete run.

1. **Build the three dictionaries once per function.** Given dense interned
   IDs, try a generation-tagged slot map for each namespace. In batches
   of 16 IDs, `VPCONFLICTD` picks first occurrences, after compacting by
   namespace. Rank first-seen IDs missing from the map, check capacity
   before narrowing, publish new slots, then fill duplicate lanes from
   their first occurrence. Reset the stamp map on generation wrap. Key
   literals by their exact kind and value. Adapting one occurrence must
   leave the dictionary unchanged. Time the map traffic, including any
   gathers and scatters. Only the property lookup is register-only. For
   a property use one `VPERMB` for 64 slots, one two-source byte permute
   for 128, or two of those and a bit-7 blend for 256. Keep a single
   property live as needed. A function's type universe need not fit a
   byte. Remap the active types losslessly or compare multiple byte
   columns with the same witness indices.
2. **Resolve locals.** For an unannotated initializer, use the result
   component. A comparison can already give a known result. A pure
   equality to another local yields a link, including in `1 + x`.
   [locals.c](locals.c) squares all such links together in 6, 7 or 8
   rounds for one, two or four pages. Check the reached slot's separate
   known bit. Preserve the other operands' constraints for validation.
   Field and element projections, unresolved calls and conditional
   arms with pending sources go on a batched worklist. Resolve a projection
   once its input becomes known, wake its users and reject unsupported
   cycles or missing definitions on no progress. Check source visibility
   separately from establishing a type.
3. **Validate the binding.** Cache a unique field candidate only after
   counting owners for that spelling in this function. Always compare
   receiver and owner. Collect ambiguous cases for a vector join keyed
   by the full pair of receiver type and field ID. Count speculation
   failures and dependent reprocessing. Do the corresponding arity, argument,
   conversion, mutability, lifetime, control and lane checks. Preserve
   source positions through compaction. Select errors in the order that
   compiler 1 specifies. A bit scan alone need not give the right diagnostic.
4. **Charge all work to the gate.** Include packing, dictionary construction,
   local resolution, rechecks and rare batches from the shared text
   output through checked types. Record instructions, mispredicts and
   cycles per original body token by stage and dictionary class on the
   locked 9700X across four code placements. The limits are **20
   instructions and 12 cycles**. Stop for the owner's decision on a miss.
   Only after passing, use the preserved tree to place compiler 1's
   instruction rows, short circuits, bounds checks, labels and jumps in
   its required order. Check exact objects and invalid-program locations
   against [#6434](https://github.com/buster14a/buster/issues/6434).

The [language design](https://github.com/buster14a/buster/blob/ba27ff7473df1051d9c6a1013205b3fcfb414b51/docs/buster-language.md)
and [C census](https://github.com/buster14a/buster-performance/tree/e03d85fa48dce4e72db586936246e19c506eba86/docs/measurements/language-l0-2026-12-25)
motivate the representation. The generated examples here provide no
evidence of occupancy, depth or ownership frequency on translated Buster.
