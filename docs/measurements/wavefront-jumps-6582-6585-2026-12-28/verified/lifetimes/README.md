# Statement expression lifetimes

The initial PR (`2702e2b9a6bc`) looked at the entire body for
aggregate re-entry. That is necessary to find a jump in the value
of a GNU statement expression, since the ordinary reader visits
the statements preceding its value separately. But a jump back
to a label outside starts a new evaluation of the expression and
cannot preserve its array. The earlier parent (`100934651f68`)
looked only to the end of the current read in cc, and at the
full body in opt.

The correction at `071dd5978dc4a6298b95d08987a7295846b01e71`
tracks each expression's own placements through the final operand,
then restores the enclosing expression. When the last indirect
jump lies past the current expression, the reverse scope pass
supplies the next indirect jump at this initializer's opening brace.
Only a jump before the end of the expression can run the
initializer again during the same lifetime.

## Initial check on Cloud

Compile the two sources with `-std=gnu17 -w -c`, adding
`--wf-opt -O2 --opt-verify --opt-report` for opt. Link with
Clang. Compare `objdump -dr` and run the first case with
`ulimit -s 1024`. Clang 23 and GCC 14 at -O0 and -O2 passed both.

* [Outer jump](expr.c) uses 145 arrays. In cc the parent and
  corrected objects are identical, reserve 0x91928 bytes and
  have no rep movsb. The first PR build reserves 0x123228
  bytes and has 145 copies. In opt both earlier versions reserve
  0x122048 with 145 calls to memcpy. The correction reserves
  0x91040 with none. Every build with the extra copies took
  SIGSEGV on the limited stack and every one without them exited 0.
* [Jump from the last operand](tail.c) takes the same array's
  last element through a pointer. Its value is always 7 on
  re-entry, independent of initializer store order. An early
  zeroing store destroys it. Parent cc failed this test. All
  other objects exited 0. Each corrected object matched the
  first PR version for its driver.

The [object hashes](initial.tsv) are for Cloud. The new
self-gate fixture in src/samples/compiler/opt/exec/jump_lists.c
also has an unused inner label, an inner forward jump and
both direct and indirect outer jumps. It checks the frame of
fresh and executes two alias cases. The gate rejected the
[uncorrected cc](reject-cc.txt) and, with corrected cc, the
[uncorrected opt](reject-opt.txt). The frame reader now counts
only subtraction from %rsp, excluding a subtraction of one from
%ebx on the same input.

The independent [inventory tool](../../corpus.c) verified all
3,682 objects of the original corpus unchanged from the first PR
on Cloud with this correction.
