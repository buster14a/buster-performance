# CPU L0 fast mode

This fixes the target and the ordering for [step 4](https://github.com/buster14a/buster/issues/6434)
before the first compiler. Use [the grammar](grammar.md) for semantics.
This is an experimental ABI on Linux x86-64. All front ends must hand
the same ordered, packed, 8-byte micro-ops to buster at `e03e5b4b8`.
A test build may add observation at checks and loop entries.

## Output contract

1. A source module has one declaration environment. Enter named types,
   constants and signatures before compiling bodies, allowing forward
   calls. Lay out record fields in declaration order with natural
   alignment and tail padding. Fixed arrays use the element's stride.
   An enum and a distinct type have their base representation. A
   variable's type and storage identity stay fixed.
2. Emit functions in definition order. Use the spelling as the global
   ELF name. Assign symbol numbers independently of scheduling and use
   one `STT_FUNC` with the exact emitted range and one FDE per definition.
   A call references the corresponding declaration. Use `CALL_REL32`
   with relocation for code symbols. The engine can bind local references.
   No helper definitions are added to the timed corpus.
3. Build the function's instruction sequence with local labels and a
   patchable frame size. Finish that sequence before publishing it.
   Outside a function, renumber its labels by adding a constant. Label
   numbers or positions in the source must never enter runtime data in
   an ordinary build. Use source order and left-to-right traversal for
   tie breaking, including errors.
4. Use `wf_mop_pack` and the `WfMopOp` formats. The engine's raw micro-op
   form is for operations missing from the vocabulary, such as a wide
   immediate, SSE, a vector instruction or `ud2`. Use `wf_emit_mop`,
   `wf_encode_flush` through the tile flush and `wf_build_elf`. All
   comparisons include code encoding, branch patching, relocations,
   names and unwind data. For a closed program resolve the remaining
   calls against the same text and supply a small process entry stub for
   execution on disk. In memory, change writable storage to executable
   after patching and enter the exported function directly.

## Calling and local storage

Use the System V integer registers rdi, rsi, rdx, rcx, r8, r9 and floating
registers xmm0 through xmm7. Each class has its own cursor. Integer
results use rax and then rdx, one floating result uses xmm0. Bool has one
byte and values 0 or 1. Callers need only supply the low part of a small
integer. The callee extends byte and word inputs before arithmetic.

A record parameter and a writable scalar parameter are passed by address.
A slice is two INTEGER eightbytes, pointer then u64 length. If the two do
not fit together they both go on the stack, preserving an available
register for the next argument. Stack words are in argument order from
rbp+16. The stack is 16-byte aligned before a call. Stage arguments in
source order, preserving earlier values and live temporaries across a
call. If all operands are simple, load the destinations directly where
safe. Put stack arguments in reverse push order after any alignment word.
A slice's writable property does not change the pair.

Use the engine's prologue and epilogue templates. Push rbp, copy rsp
to rbp, push the assigned prefix of rbx, r13, r14, r15, r12 and subtract
the frame size. Give a use weight 1 outside loops and multiply by 8 at
each enclosing loop, saturating the score. Break ties by first occurrence.
Prefer the highest-scoring repeatedly used integer names and reference
bases. Do not assign preserved registers to aggregate values, floats
or address-taken scalar values. Allocate aligned local slots below saved
registers. Reuse scratch space on returning to a shallower expression.
Restore the saved registers from rbp-relative slots in push order,
then `LEAVE_RET`. This prefix and suffix are part of the engine's unwind
contract, including when there are no locals.

## Instruction selection

Keep one bounded expression per statement. A row identifies the operator,
its operands, type and binding or constant. The same row can be discovered
by streaming, by a mask in a window or by a pass over columns. A fully
typed row needs no further parsing in the instruction selector.

* Number expression temporaries by depth. The integer result starts in
  rax. Deeper values use r10, r11, r8 and r9. Reserve rcx and rdx for
  shift counts, division, addresses and shuttles. Save the left value
  when a deeper temporary does not fit and reload after computing the
  right. Count maximum depth and spills. Never reject a valid 64-token
  statement just for exceeding the register count.
* Evaluate the left operand, then the right. Use immediate arithmetic
  when the machine immediate suffices. Use an existing register or a
  memory-source micro-op for a simple right name when its representation
  permits it. Avoid moves to the same register unless extension matters.
  Identity conversions need no instruction. Large constants use the
  low 32 bits for word operations, a sign-extendible immediate where
  possible, otherwise a full 64-bit load.
* Integer operations are 32 or 64 bits. Keep unsigned small results
  zero-extended and signed small results sign-extended to 32 bits.
  Use `MOVZX` or `MOVSX` after operations whose high bits could escape.
  Sign-extend a negative signed word on widening to 64 bits. For shifts
  test unsigned counts against the language width. Oversized counts
  produce zero or a replicated sign. Guard a zero divisor, use negation
  or a zero remainder for signed division by −1, otherwise use
  `CDQ_IDIV` or `XOR_DIV`. Reserve rax and rdx around the division.
  A constant case may omit a provably unnecessary guard.
* Use scalar SSE at the operand width for ordinary floating operations,
  transporting the bits without conversion through integer temporaries.
  Preserve IEEE unordered comparison behavior and separate rounding.
  Use the selected CPU target for vector operations and do not touch
  storage in inactive lanes.
* Use an unsigned comparison against the length before computing the
  address of an element. Follow with a scaled `LEA_SIB` for strides
  1, 2, 4 and 8, or multiply by the stride and add the base. Fold field
  displacements into loads and stores. Read `.count` as u32. Evaluate the
  assignment RHS before addressing the destination. Evaluate an indexed
  destination once, including for compound assignments.
* Compare in the operand's signedness. A value comparison produces a
  canonical bool with `SETCC`. A control test may use `JCC_REL32` directly.
  Short-circuit an `and` on false and an `or` on true. Compile only the
  selected arm of `when` for the target. For a conditional expression
  both paths write the same destination. A switch evaluates its selector
  once, compares in source order and has no implicit fallthrough into an
  arm. Branch to the loop header on continue (the increment for a range)
  and to the loop exit on break.
* Reserve one failure block per function as needed. Its ordinary action
  is `ud2`. In the observing build identify each guard by its one-based
  token ordinal, pass it to `l0_fail` and call `l0_tick` on entering a
  loop iteration. Place any failure code before the common epilogue.
  Return paths skip it.

## Effects, parallel loops and errors

First compile with declared writable parameters. Log direct writes beyond
the signature, calls, argument sources and explicit mutations. Propagate
the required bits over call edges in waves to a fixed point. Recompile
only affected bodies, retaining the original publication order. The
strict checker diagnoses omitted annotations. Treat a pure foreign
declaration as a promise. Other imported effects need an explicit
capability. Reject a cycle of ordinary calls.

Track the storage root of a view through local copies. Two operands
reaching the same storage conflict when one is an exclusive argument.
A reset ends the lifetime of prior views. A foreach write to shared
storage must use its own iteration's index or a private claimed interval.
A shifted or unproved read from the same written storage is an error.
Allow per-iteration locals, recognized reductions and last values.
Reject a claim in a nested loop, or a second site for the same counter.

A range is half-open. A lane group processes only its live indices.
With ordered claims, obtain per-iteration counts, with zero for an
unreached claim, and compute exclusive starting offsets in index order
from the incoming counter. Check overflow and bounds. Give a claimed
slice exactly the requested count. Run the writes with those offsets.
A single lane may combine these steps. Fold sums modulo their type and
keep the last setting index. The test matrix uses widths 1, 4, 16, 64.
A failing iteration stops execution. Compare the failure, leaving any
partial parallel writes unspecified.

Pinpoint the offending token, discard an invalid function's unpublished
rows, and start the next function from its indexed declaration. No part
of a rejected body's unfinished control, effects or symbols may reach
that next function. A diagnostic run may request the surviving objects
for comparison. Ordinary compilation fails on an error.
